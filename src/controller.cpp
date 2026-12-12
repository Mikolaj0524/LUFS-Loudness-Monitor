/*
LUFS Loudness Monitor
Copyright (C) 2026 Mikolaj0524 contact@host-it.space

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 2 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License along
with this program. If not, see <https://www.gnu.org/licenses/>
*/

#include "controller.h"
#include "metric.h"
#include "obs_utils.h"
#include "qt_utils.h"
#include "types/level_response.h"

#include <QAction>
#include <QDialog>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QList>
#include <QMainWindow>
#include <QMenu>
#include <QSettings>
#include <QSignalBlocker>
#include <QSlider>
#include <QString>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <mutex>
#include <string>
#include <vector>

namespace {
    constexpr const char* k_settings_org = "host-it";
    constexpr const char* k_settings_app = "obs-lufs-monitor";
    constexpr const char* k_settings_stats = "stats";
}

Controller::Controller(QObject* parent) : QObject(parent)
{
    QSettings preferences(QString::fromLatin1(k_settings_org), QString::fromLatin1(k_settings_app));
    stat_mask.store(preferences.value(QString::fromLatin1(k_settings_stats), quint32(Stats::all)).toUInt() &
                    Stats::all);

    timer = new QTimer(this);
    timer->setInterval(Consts::Polling::interval_ms);
    connect(timer, &QTimer::timeout, this, &Controller::tick);
    obs_frontend_add_event_callback(on_frontend_event, this);
    signal_handler_connect(obs_get_signal_handler(), "source_rename", on_source_rename, this);
    timer->start();

    lufs_range.min = std::clamp(preferences.value(QStringLiteral("min_lufs"), lufs_range.min).toDouble(),
                                LufsRange::lowest,
                                LufsRange::highest);
    lufs_range.target = std::clamp(preferences.value(QStringLiteral("target_lufs"), lufs_range.target).toDouble(),
                                   lufs_range.min,
                                   LufsRange::highest);
    lufs_range.max = std::clamp(preferences.value(QStringLiteral("max_lufs"), lufs_range.max).toDouble(),
                                lufs_range.target,
                                LufsRange::highest);
}

Controller::~Controller()
{
    shutdown();
}

void Controller::shutdown()
{
    if (stopped)
        return;

    stopped = true;

    obs_frontend_remove_event_callback(on_frontend_event, this);
    signal_handler_disconnect(obs_get_signal_handler(), "source_rename", on_source_rename, this);
    timer->stop();
    ObsUtils::detach_all(this, hooked, mutex_hooks);
    remove_cards({});

    if (dock)
        obs_frontend_remove_dock("lufs_mixer_fallback_dock");
}

void Controller::on_frontend_event(enum obs_frontend_event event, void* param)
{
    auto* controller = static_cast<Controller*>(param);

    switch (event) {
        case OBS_FRONTEND_EVENT_SCENE_COLLECTION_CLEANUP: {
            controller->timer->stop();
            ObsUtils::detach_all(controller, controller->hooked, controller->mutex_hooks);
            controller->remove_cards({});

            std::lock_guard<std::mutex> lock(controller->mutex_states);
            controller->states.clear();
            break;
        }
        case OBS_FRONTEND_EVENT_SCENE_COLLECTION_CHANGED:
            controller->rescan_countdown = 0;
            controller->force_rebuild = true;
            controller->timer->start();
            break;
        case OBS_FRONTEND_EVENT_EXIT:
            controller->shutdown();
            break;
        default:
            break;
    }
}

void Controller::remove_cards(const std::vector<std::string>& keep)
{
    std::lock_guard<std::mutex> lock(mutex_cards);

    using CardMap = std::map<std::string, CardWidgets>;
    std::array<CardMap*, 2> maps{&mixer_cards, &fallback_cards};

    for (CardMap* map : maps) {
        for (auto it = map->begin(); it != map->end();) {
            if (std::find(keep.begin(), keep.end(), it->first) != keep.end()) {
                ++it;
                continue;
            }

            delete it->second.card.data();
            it = map->erase(it);
        }
    }

    for (auto it = mixer_targets.begin(); it != mixer_targets.end();) {
        if (std::find(keep.begin(), keep.end(), it->first) != keep.end())
            ++it;
        else
            it = mixer_targets.erase(it);
    }
}

QWidget* Controller::find_mixer_target(const std::string& name,
                                       const QString& qname,
                                       QMainWindow* window,
                                       bool force_scan)
{
    auto cached = mixer_targets.find(name);
    if (cached != mixer_targets.end() && cached->second)
        return cached->second.data();

    if (!force_scan && mixer_cards.find(name) == mixer_cards.end())
        return nullptr;

    QList<QWidget*> widgets = window->findChildren<QWidget*>();
    for (QWidget* w : widgets) {
        if (!w || w == dock || (dock && dock->isAncestorOf(w)))
            continue;

        if (w->objectName().compare(qname, Qt::CaseInsensitive) == 0 && w->layout()) {
            mixer_targets[name] = w;
            return w;
        }
    }

    mixer_targets.erase(name);
    return nullptr;
}

void Controller::tick()
{
    if (stopped)
        return;

    uint32_t mask = stat_mask.load();
    if (force_rebuild) {
        std::lock_guard<std::mutex> lock(mutex_cards);

        for (auto& [_, w] : mixer_cards)
            w.built = false;

        for (auto& [_, w] : fallback_cards)
            w.built = false;

        force_rebuild = false;
    }

    std::vector<std::string> names;
    ObsUtils::sync_sources(names, hooked, mutex_hooks, mutex_states, states, mask, lufs_range, this);
    remove_cards(names);

    QMainWindow* window = QtUtils::get_main_window();
    if (!window)
        return;

    QtUtils::init_dock(dock, layout);

    const bool scan = (rescan_countdown <= 0);
    if (scan)
        rescan_countdown = Consts::Polling::rescan_ticks;
    else
        --rescan_countdown;

    std::map<std::string, SourceState> snapshot;
    {
        std::lock_guard<std::mutex> lock(mutex_states);
        snapshot = states;
    }

    CardOptions options;
    options.stats = mask;
    options.range = lufs_range;
    options.toggle = [this](const std::string& name, bool checked) {
        set_auto_adjust(name, checked);
    };
    options.open_menu = [this](const QPoint& pos) {
        show_menu(pos);
    };

    for (std::string& name : names) {
        auto it = snapshot.find(name);
        if (it == snapshot.end())
            continue;

        SourceState& state = it->second;
        QString qname = QString::fromStdString(name);
        LevelResponse result = Metric::analyze_lufs(state.out_lufs, state.muted, state.silence, lufs_range);

        QWidget* target = find_mixer_target(name, qname, window, scan);
        if (target) {
            QtUtils::attach_card(target, name, qname, state, result, options, mutex_cards, mixer_cards, fallback_cards);
        } else {
            QtUtils::update_dock_card(layout,
                                      name,
                                      qname,
                                      state,
                                      result,
                                      options,
                                      mutex_cards,
                                      mixer_cards,
                                      fallback_cards);
        }
    }
}

void Controller::on_audio_data(obs_source_t* source, const struct audio_data* data, bool muted)
{
    if (stopped)
        return;

    ObsUtils::process_audio(source, data, muted, stat_mask.load(std::memory_order_relaxed), mutex_states, states);
}

void Controller::set_auto_adjust(const std::string& name, bool checked)
{
    std::lock_guard<std::mutex> lock(mutex_states);
    auto item = states.find(name);
    if (item != states.end()) {
        item->second.auto_adjust = checked;
        item->second.agc_ms = 0.0;
    }
}

void Controller::set_stat(uint32_t bit, bool enabled)
{
    uint32_t mask = stat_mask.load();
    uint32_t next = enabled ? (mask | bit) : (mask & ~bit);
    if (next == mask)
        return;

    stat_mask.store(next);
    force_rebuild = true;

    QSettings prefs(QString::fromLatin1(k_settings_org), QString::fromLatin1(k_settings_app));
    prefs.setValue(QString::fromLatin1(k_settings_stats), quint32(next));
}

void Controller::show_menu(const QPoint& pos)
{
    if (stopped)
        return;

    QMenu menu;
    uint32_t current = stat_mask.load();

    for (const auto& info : Stats::list) {
        QAction* act = menu.addAction(QString::fromUtf8(info.name));
        act->setCheckable(true);
        act->setChecked((current & info.bit) != 0);
        QObject::connect(act, &QAction::triggered, this, [this, bit = info.bit](bool checked) {
            set_stat(bit, checked);
        });
    }

    menu.addSeparator();

    QAction* custom_act = menu.addAction(QStringLiteral("LUFS Target"));
    QObject::connect(custom_act, &QAction::triggered, this, [this]() {
        QDialog dlg(QtUtils::get_main_window());
        dlg.setWindowTitle(QStringLiteral("LUFS Faders"));
        dlg.setMinimumWidth(340);

        auto* root = new QVBoxLayout(&dlg);

        auto to_text = [](int tenths) {
            return QStringLiteral("%1 LUFS").arg(tenths / 10.0, 0, 'f', 1);
        };

        auto make_fader_row = [&dlg, root, to_text](const QString& title, double initial) {
            auto* top = new QHBoxLayout();
            auto* val = new QLabel(&dlg);
            top->addWidget(new QLabel(title, &dlg));
            top->addStretch(1);
            top->addWidget(val);

            auto* slider = new QSlider(Qt::Horizontal, &dlg);
            slider->setRange(qRound(LufsRange::lowest * 10.0), qRound(LufsRange::highest * 10.0));
            slider->setSingleStep(1);
            slider->setPageStep(10);
            slider->setValue(qRound(initial * 10.0));
            val->setText(to_text(slider->value()));

            root->addLayout(top);
            root->addWidget(slider);
            return std::make_pair(slider, val);
        };

        auto [min_slider, min_val] = make_fader_row(QStringLiteral("Min LUFS"), lufs_range.min);
        auto [target_slider, target_val] = make_fader_row(QStringLiteral("Target LUFS"), lufs_range.target);
        auto [max_slider, max_val] = make_fader_row(QStringLiteral("Max LUFS"), lufs_range.max);

        auto refresh = [=,
                        min_s = min_slider,
                        tgt_s = target_slider,
                        max_s = max_slider,
                        min_l = min_val,
                        tgt_l = target_val,
                        max_l = max_val](int changed_id) {
            int v_min = min_s->value();
            int v_tgt = tgt_s->value();
            int v_max = max_s->value();

            if (changed_id == 0) {
                v_tgt = std::max(v_tgt, v_min);
                v_max = std::max(v_max, v_tgt);
            } else if (changed_id == 1) {
                v_min = std::min(v_min, v_tgt);
                v_max = std::max(v_max, v_tgt);
            } else {
                v_tgt = std::min(v_tgt, v_max);
                v_min = std::min(v_min, v_tgt);
            }

            QSignalBlocker b1(min_s);
            QSignalBlocker b2(tgt_s);
            QSignalBlocker b3(max_s);

            min_s->setValue(v_min);
            tgt_s->setValue(v_tgt);
            max_s->setValue(v_max);

            min_l->setText(to_text(v_min));
            tgt_l->setText(to_text(v_tgt));
            max_l->setText(to_text(v_max));
        };

        QObject::connect(min_slider, &QSlider::valueChanged, &dlg, [refresh](int) { refresh(0); });
        QObject::connect(target_slider, &QSlider::valueChanged, &dlg, [refresh](int) { refresh(1); });
        QObject::connect(max_slider, &QSlider::valueChanged, &dlg, [refresh](int) { refresh(2); });

        auto* buttons =
            new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel | QDialogButtonBox::RestoreDefaults,
                                 &dlg);
        QObject::connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
        QObject::connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
        QObject::connect(buttons->button(QDialogButtonBox::RestoreDefaults),
                         &QPushButton::clicked,
                         &dlg,
                         [min_s = min_slider, tgt_s = target_slider, max_s = max_slider]() {
                             const LufsRange def;
                             min_s->setValue(qRound(def.min * 10.0));
                             tgt_s->setValue(qRound(def.target * 10.0));
                             max_s->setValue(qRound(def.max * 10.0));
                         });
        root->addWidget(buttons);

        if (dlg.exec() != QDialog::Accepted)
            return;

        lufs_range.min = min_slider->value() / 10.0;
        lufs_range.target = target_slider->value() / 10.0;
        lufs_range.max = max_slider->value() / 10.0;

        QSettings prefs(QString::fromLatin1(k_settings_org), QString::fromLatin1(k_settings_app));
        prefs.setValue(QStringLiteral("min_lufs"), lufs_range.min);
        prefs.setValue(QStringLiteral("target_lufs"), lufs_range.target);
        prefs.setValue(QStringLiteral("max_lufs"), lufs_range.max);

        force_rebuild = true;
    });

    menu.exec(pos);
}

void Controller::on_source_rename(void* param, calldata_t* data)
{
    Controller* controller = static_cast<Controller*>(param);
    const char* prev = calldata_string(data, "prev_name");
    const char* next = calldata_string(data, "new_name");
    if (!prev || !next)
        return;

    QMetaObject::invokeMethod(controller, [controller, p = std::string(prev), n = std::string(next)] {
        controller->rename_source(p, n);
    });
}

void Controller::rename_source(const std::string& prev, const std::string& next)
{
    if (stopped || prev == next)
        return;

    auto target = mixer_targets.find(prev);
    if (target != mixer_targets.end() && target->second) {
        target->second->setObjectName(QString::fromStdString(next));
        mixer_targets[next] = target->second;
        mixer_targets.erase(prev);
    }

    std::lock_guard<std::mutex> lock(mutex_states);
    auto state = states.find(prev);
    if (state != states.end()) {
        states[next] = state->second;
        states.erase(prev);
    }

    rescan_countdown = 0;
}
