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

#include "qt_utils.h"
#include "metric.h"

#include <obs-frontend-api.h>

#include <QGridLayout>
#include <QBoxLayout>
#include <QFontMetrics>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLayout>
#include <QLayoutItem>
#include <QMainWindow>
#include <QObject>
#include <QPushButton>
#include <QScrollArea>
#include <QSizePolicy>
#include <QString>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <array>
#include <map>
#include <mutex>
#include <string>
#include <vector>

const QString css_normal = QtUtils::apply_label_style(QStringLiteral("#e2e8f0")),
              css_sub = QtUtils::apply_label_style(QStringLiteral("#94a3b8")),
              css_warn = QtUtils::apply_label_style(QStringLiteral("#fbbf24"), true),
              css_clip = QtUtils::apply_label_style(QStringLiteral("#f87171"), true);

QMainWindow* QtUtils::get_main_window()
{
    return static_cast<QMainWindow*>(obs_frontend_get_main_window());
}

QString QtUtils::format_stat_value(uint32_t stat, const SourceState& stats)
{
    switch (stat) {
        case Stats::Rms:
            return Metric::format_db(stats.out_rms, stats.muted);

        case Stats::Peak:
            return Metric::format_db(stats.out_peak_db, stats.muted);

        case Stats::TruePeak:
            return Metric::format_db(stats.out_tp_db, stats.muted);

        case Stats::Lra:
            return QString::number(stats.lra, 'f', 1);

        case Stats::Crest:
            return QString::number(stats.crest_db, 'f', 1);

        case Stats::Noise:
            return Metric::format_db(stats.noise_db, stats.muted);

        case Stats::Corr:
            return stats.stereo ? QString::number(stats.stereo_corr, 'f', 2) : QStringLiteral("N/A");

        case Stats::Dc:
            return Metric::format_db(stats.dc_db, stats.muted);

        case Stats::Clip:
            return QString::number(stats.clips);

        case Stats::Silence:
            return stats.silence ? QStringLiteral("%1s").arg(stats.silence_sec, 0, 'f', 1) : QStringLiteral("ACT");

        case Stats::In:
            return QStringLiteral("%1/%2").arg(Metric::format_db(stats.in_lufs, false),
                                               Metric::format_db(stats.in_peak_db, false));

        default:
            return QString();
    }
}

RowWidgets QtUtils::make_row(QWidget* widget, int width, const QString& tooltip)
{
    auto* row = new QWidget(widget);
    row->setMinimumWidth(width);
    row->setMinimumHeight(0);
    row->setFixedWidth(width);
    row->setFixedHeight(Consts::Ui::row_h);
    row->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    row->setStyleSheet(QStringLiteral("background: transparent; border: none;"));
    if (!tooltip.isEmpty())
        row->setToolTip(tooltip);

    auto* box = new QHBoxLayout(row);
    box->setContentsMargins(0, 0, 0, 0);
    box->setSpacing(2);

    auto* key_label = new QLabel(row);
    key_label->setMinimumWidth(0);
    key_label->setMinimumHeight(0);
    key_label->setFixedHeight(Consts::Ui::row_h);
    key_label->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    key_label->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);

    auto* val_label = new QLabel(row);
    val_label->setMinimumWidth(0);
    val_label->setMinimumHeight(0);
    val_label->setFixedHeight(Consts::Ui::row_h);
    val_label->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    val_label->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);

    box->addWidget(key_label, 0);
    box->addWidget(val_label, 1);

    return {row, key_label, val_label};
}

LineData QtUtils::format_stat(uint32_t stat, const SourceState& s)
{
    const QString val = format_stat_value(stat, s);
    const QString key = stat_key_name(stat);

    switch (stat) {
        case Stats::Rms:
        case Stats::Peak:
        case Stats::TruePeak:
        case Stats::Lra:
        case Stats::Crest:
            return {QStringLiteral("%1 %2").arg(key, val), &css_normal};

        case Stats::Noise:
        case Stats::In:
            return {QStringLiteral("%1 %2").arg(key, val), &css_sub};

        case Stats::Corr:
            return {QStringLiteral("%1 %2").arg(key, val), (s.stereo && s.stereo_corr < 0.0) ? &css_warn : &css_sub};

        case Stats::Dc:
            return {QStringLiteral("%1 %2").arg(key, val),
                    (!s.muted && s.dc_db > Consts::Signal::dc_warn_db) ? &css_warn : &css_sub};

        case Stats::Clip:
            return {QStringLiteral("%1 %2").arg(key, val), s.clips > 0 ? &css_clip : &css_normal};

        case Stats::Silence:
            return {QStringLiteral("%1 %2").arg(key, val), s.silence ? &css_warn : &css_sub};

        default:
            return {QString(), &css_sub};
    }
}

QString QtUtils::stat_tooltip(uint32_t stat)
{
    for (auto& info : Stats::list)
        if (info.bit == stat)
            return QString::fromLatin1(info.description);

    return QString();
}

QString QtUtils::stat_key_name(uint32_t stat)
{
    for (auto& info : Stats::list)
        if (info.bit == stat)
            return QString::fromLatin1(info.short_name);

    return QString();
}

QString QtUtils::apply_label_style(const QString& color, bool bold)
{
    return QStringLiteral(
               "QLabel { color: %1; font-family: 'JetBrains Mono', 'Fira Code', 'Consolas', monospace; font-size: 12px; %2 padding: 0px; margin: 0px; background: transparent; border: none; }")
        .arg(color, bold ? QStringLiteral("font-weight: 700;") : QStringLiteral("font-weight: 500;"));
}

void QtUtils::bind_context_menu(QFrame* card, const CardOptions& options)
{
    card->setContextMenuPolicy(Qt::CustomContextMenu);
    QObject::connect(card,
                     &QWidget::customContextMenuRequested,
                     card,
                     [card, open = options.open_menu](const QPoint& pos) {
                         if (open)
                             open(card->mapToGlobal(pos));
                     });
}

void QtUtils::init_dock(QPointer<QWidget>& dock, QPointer<QVBoxLayout>& layout)
{
    if (dock)
        return;

    QScrollArea* scroll = new QScrollArea();
    scroll->setWidgetResizable(true);

    QWidget* container = new QWidget();
    QVBoxLayout* box = new QVBoxLayout(container);
    box->setContentsMargins(10, 10, 10, 10);
    box->setSpacing(8);
    box->setAlignment(Qt::AlignTop);

    scroll->setWidget(container);

    if (!obs_frontend_add_dock_by_id("lufs_mixer_fallback_dock", "LUFS Mixer", scroll)) {
        delete scroll;
        return;
    }

    dock = scroll;
    layout = box;
}

void QtUtils::clear_layout(QLayout* layout)
{
    if (!layout)
        return;

    while (QLayoutItem* item = layout->takeAt(0)) {
        if (QLayout* sub_layout = item->layout()) {
            clear_layout(sub_layout);
        } else if (QWidget* widget = item->widget()) {
            widget->hide();
            delete widget;
        }

        delete item;
    }
}

void QtUtils::build_card(QFrame* card,
                         CardWidgets& widget,
                         std::string& name,
                         int width,
                         bool vertical,
                         CardOptions& options)
{
    if (QLayout* old = card->layout()) {
        clear_layout(old);
        delete old;
    }

    lufs_val_labels.erase(card);
    stat_val_labels[card].fill(nullptr);

    widget.width = width;
    widget.vertical = vertical;
    widget.mask = options.stats;
    widget.title_label = nullptr;
    widget.badge_label = nullptr;
    widget.auto_button = nullptr;
    widget.lufs_label = nullptr;
    widget.stat_labels.fill(nullptr);

    card->setMinimumWidth(0);
    card->setFixedWidth(width);
    card->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

    int inner_w = std::max(96, width - (vertical ? 10 : 16));
    int badge_w = std::max(46, std::min(Consts::Ui::badge_w, inner_w - Consts::Ui::button_w - 6));

    widget.title_label = new QLabel(card);
    widget.title_label->setMinimumWidth(0);
    widget.title_label->setFixedHeight(18);
    widget.title_label->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    widget.title_label->setVisible(widget.show_title);

    widget.badge_label = new QLabel(card);
    widget.badge_label->setAlignment(Qt::AlignCenter);
    widget.badge_label->setMinimumHeight(0);
    widget.badge_label->setMinimumWidth(0);
    widget.badge_label->setFixedWidth(badge_w);
    widget.badge_label->setFixedHeight(Consts::Ui::badge_h);
    widget.badge_label->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    widget.auto_button = new QPushButton(QStringLiteral("AUTO"), card);
    widget.auto_button->setCheckable(true);
    widget.auto_button->setMinimumWidth(0);
    widget.auto_button->setMinimumHeight(0);
    widget.auto_button->setFixedWidth(Consts::Ui::button_w);
    widget.auto_button->setFixedHeight(Consts::Ui::badge_h);
    widget.auto_button->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    widget.auto_button->setToolTip(QStringLiteral("Auto-adjust volume toward %1 LUFS (%2..%3 LUFS)")
                                       .arg(options.range.target, 0, 'f', 1)
                                       .arg(options.range.min, 0, 'f', 1)
                                       .arg(options.range.max, 0, 'f', 1));

    QObject::connect(widget.auto_button, &QPushButton::toggled, card, [cb = options.toggle, name](bool checked) {
        if (cb)
            cb(name, checked);
    });

    std::vector<QWidget*> rows;
    rows.reserve(1 + Stats::count);

    RowWidgets lufs_kv = make_row(card, vertical ? inner_w : 108);
    lufs_kv.key->setText(QStringLiteral("LUFS"));
    widget.lufs_label = lufs_kv.key;
    lufs_val_labels[card] = lufs_kv.val;
    rows.push_back(lufs_kv.row);

    for (int i = 0; i < Stats::count; i++) {
        if ((options.stats & Stats::list[i].bit) == 0)
            continue;

        RowWidgets stat_kv = make_row(card, vertical ? inner_w : 108, stat_tooltip(Stats::list[i].bit));
        stat_kv.key->setText(stat_key_name(Stats::list[i].bit));
        widget.stat_labels[i] = stat_kv.key;
        stat_val_labels[card][i] = stat_kv.val;
        rows.push_back(stat_kv.row);
    }

    if (vertical) {
        int controls_h = Consts::Ui::badge_h + 4;
        int title_h = widget.show_title ? 20 : 0;
        int rows_h = static_cast<int>(rows.size()) * (Consts::Ui::row_h + 2);
        card->setFixedHeight(10 + title_h + controls_h + rows_h);

        auto* root = new QVBoxLayout(card);
        root->setContentsMargins(5, 5, 5, 5);
        root->setSpacing(2);

        if (widget.show_title) {
            widget.title_label->setFixedWidth(inner_w);
            root->addWidget(widget.title_label);
        }

        auto* controls_row = new QHBoxLayout();
        controls_row->setContentsMargins(0, 1, 0, 2);
        controls_row->setSpacing(4);
        controls_row->addWidget(widget.badge_label, 1);
        controls_row->addWidget(widget.auto_button, 0);
        root->addLayout(controls_row);

        for (QWidget* row : rows) {
            row->setFixedWidth(inner_w);
            root->addWidget(row);
            row->show();
        }
    } else {
        int title_w = widget.show_title ? std::max(80, std::min(140, inner_w / 6)) : 0;
        int fixed_w = title_w + badge_w + Consts::Ui::button_w + (widget.show_title ? 18 : 12);
        int cell_w = 108;
        size_t cols = static_cast<size_t>(std::max(1, (inner_w - fixed_w) / (cell_w + 8)));
        size_t grid_rows = (rows.size() + cols - 1) / cols;
        card->setFixedHeight(std::max(34, 10 + static_cast<int>(grid_rows) * (Consts::Ui::row_h + 3)));

        auto* root = new QHBoxLayout(card);
        root->setContentsMargins(8, 5, 8, 5);
        root->setSpacing(8);

        if (widget.show_title) {
            widget.title_label->setFixedWidth(title_w);
            root->addWidget(widget.title_label);
        }
        root->addWidget(widget.badge_label);
        root->addWidget(widget.auto_button);

        auto* grid = new QGridLayout();
        grid->setContentsMargins(0, 0, 0, 0);
        grid->setHorizontalSpacing(10);
        grid->setVerticalSpacing(3);

        for (size_t i = 0; i < rows.size(); i++) {
            rows[i]->setFixedWidth(cell_w);
            grid->addWidget(rows[i], static_cast<int>(i / cols), static_cast<int>(i % cols));
            rows[i]->show();
        }

        root->addLayout(grid);
        root->addStretch(1);
    }

    widget.built = true;
}

void QtUtils::update_card(CardWidgets& widget,
                          SourceState& state,
                          QString& source,
                          LevelResponse& result,
                          int width,
                          bool vertical,
                          std::string& name,
                          CardOptions& options)
{
    if (!widget.card)
        return;

    if (!widget.built || widget.vertical != vertical || widget.width != width || widget.mask != options.stats)
        build_card(widget.card, widget, name, width, vertical, options);

    widget.card->setMinimumWidth(0);
    widget.card->setFixedWidth(widget.width);

    QString card_css = QStringLiteral("QFrame#obs_lufs_card { background: transparent; border: none; }");
    if (widget.card->styleSheet() != card_css)
        widget.card->setStyleSheet(card_css);

    int inner_w = std::max(96, widget.width - (vertical ? 10 : 16));

    if (widget.title_label) {
        int title_w = vertical ? inner_w : widget.title_label->width();
        QFontMetrics fm(widget.title_label->font());
        widget.title_label->setText(fm.elidedText(source, Qt::ElideRight, std::max(36, title_w)));
        widget.title_label->setToolTip(source);

        QString title_css = QStringLiteral(
            "QLabel { color: #f1f5f9; font-family: 'Segoe UI', 'Open Sans', sans-serif; font-size: 12px; font-weight: 600; padding: 0px; margin: 0px; background: transparent; border: none; }");
        if (widget.title_label->styleSheet() != title_css)
            widget.title_label->setStyleSheet(title_css);
    }

    if (widget.badge_label) {
        widget.badge_label->setText(result.badge);
        QString badge_css =
            QStringLiteral(
                "QLabel {color: %1; background-color: %2; border: 1px solid %3; border-radius: 3px; font-family: 'Consolas', monospace; font-size: 11px; font-weight: 700; padding: 0px 4px; margin: 0px;}")
                .arg(result.color_hex, result.bg_hex, result.border_hex);
        if (widget.badge_label->styleSheet() != badge_css)
            widget.badge_label->setStyleSheet(badge_css);
    }

    if (widget.auto_button) {
        if (widget.auto_button->isChecked() != state.auto_adjust) {
            widget.auto_button->blockSignals(true);
            widget.auto_button->setChecked(state.auto_adjust);
            widget.auto_button->blockSignals(false);
        }

        QString btn_css =
            state.auto_adjust
                ? QStringLiteral(
                      "QPushButton { color: #082f49; background-color: #38bdf8; border: 1px solid #7dd3fc; border-radius: 3px; font-family: 'Consolas', monospace; font-size: 11px; font-weight: 700; padding: 0px 4px; margin: 0px; }")
                : QStringLiteral(
                      "QPushButton { color: #cbd5e1; background-color: rgba(148, 163, 184, 0.14); border: 1px solid rgba(148, 163, 184, 0.35); border-radius: 3px; font-family: 'Consolas', monospace; font-size: 11px; font-weight: 700; padding: 0px 4px; margin: 0px; }");

        if (widget.auto_button->styleSheet() != btn_css)
            widget.auto_button->setStyleSheet(btn_css);
    }

    QLabel* lufs_val = lufs_val_labels[widget.card];
    if (widget.lufs_label && lufs_val) {
        widget.lufs_label->setText(QStringLiteral("LUFS"));
        lufs_val->setText(Metric::format_db(state.out_lufs, state.muted));

        QString key_css = QStringLiteral(
            "QLabel { color: #94a3b8; font-family: 'Consolas', monospace; font-size: 12px; font-weight: 600; padding: 0px; margin: 0px; background: transparent; border: none; }");
        QString val_css =
            QStringLiteral(
                "QLabel { color: %1; font-family: 'Consolas', monospace; font-size: 12px; font-weight: 700; padding: 0px; margin: 0px; background: transparent; border: none; }")
                .arg(result.color_hex);

        if (widget.lufs_label->styleSheet() != key_css)
            widget.lufs_label->setStyleSheet(key_css);

        if (lufs_val->styleSheet() != val_css)
            lufs_val->setStyleSheet(val_css);
    }

    auto& array = stat_val_labels[widget.card];
    for (int i = 0; i < Stats::count; i++) {
        QLabel* key_label = widget.stat_labels[i];
        QLabel* value_label = array[i];
        if (!key_label || !value_label)
            continue;

        const uint32_t bit = Stats::list[i].bit;
        LineData line = format_stat(bit, state);

        key_label->setText(stat_key_name(bit));
        value_label->setText(format_stat_value(bit, state));

        if (key_label->styleSheet() != css_sub)
            key_label->setStyleSheet(css_sub);

        if (value_label->styleSheet() != *line.css)
            value_label->setStyleSheet(*line.css);
    }
}

void QtUtils::attach_card(QWidget* widget,
                          std::string& name,
                          QString& source,
                          SourceState& state,
                          LevelResponse& result,
                          CardOptions& options,
                          std::mutex& mutex_cards,
                          std::map<std::string, CardWidgets>& mixer_cards,
                          std::map<std::string, CardWidgets>& fallback_cards)
{
    if (!widget)
        return;

    bool vertical = is_vertical(widget);
    int width = calc_width(widget, vertical);

    std::lock_guard<std::mutex> lock(mutex_cards);

    auto item = fallback_cards.find(name);
    if (item != fallback_cards.end()) {
        lufs_val_labels.erase(item->second.card.data());
        stat_val_labels.erase(item->second.card.data());
        delete item->second.card.data();
        fallback_cards.erase(item);
    }

    CardWidgets& w = mixer_cards[name];
    if (!w.card) {
        w.card = new QFrame(widget);
        w.card->setObjectName(QStringLiteral("obs_lufs_card"));
        bind_context_menu(w.card, options);
        build_card(w.card, w, name, width, vertical, options);

        if (widget->layout()) {
            widget->layout()->addWidget(w.card);
        } else {
            w.card->setParent(widget);
            w.card->move(4, 2);
            w.card->show();
        }
    }

    update_card(w, state, source, result, width, vertical, name, options);
}

void QtUtils::update_dock_card(QVBoxLayout* layout,
                               std::string& name,
                               QString& source,
                               SourceState& state,
                               LevelResponse& result,
                               CardOptions& options,
                               std::mutex& mutex_cards,
                               std::map<std::string, CardWidgets>& mixer_cards,
                               std::map<std::string, CardWidgets>& fallback_cards)
{
    if (!layout)
        return;

    std::lock_guard<std::mutex> lock(mutex_cards);

    auto item = mixer_cards.find(name);
    if (item != mixer_cards.end()) {
        lufs_val_labels.erase(item->second.card.data());
        stat_val_labels.erase(item->second.card.data());
        delete item->second.card.data();
        mixer_cards.erase(item);
    }

    CardWidgets& widget = fallback_cards[name];
    if (!widget.card) {
        widget.show_title = true;
        widget.card = new QFrame(layout->parentWidget());
        widget.card->setObjectName(QStringLiteral("obs_lufs_card"));
        bind_context_menu(widget.card, options);
        build_card(widget.card, widget, name, Consts::Ui::dock_card_w, true, options);
        layout->addWidget(widget.card);
    }

    update_card(widget, state, source, result, Consts::Ui::dock_card_w, true, name, options);
}

bool QtUtils::is_vertical(QWidget* widget)
{
    if (!widget)
        return false;

    return widget->width() < widget->height();
}

int QtUtils::calc_width(QWidget* widget, bool vertical)
{
    if (!widget || widget->width() <= 0)
        return vertical ? Consts::Ui::def_v_card_w : Consts::Ui::min_h_card_w;

    constexpr int margin = 8;
    int min = vertical ? Consts::Ui::min_v_card_w : Consts::Ui::min_h_card_w;
    int max = vertical ? Consts::Ui::max_v_card_w : Consts::Ui::max_h_card_w;

    return std::clamp(widget->width() - margin, min, max);
}

void QtUtils::configure_label(QLabel* label, int width)
{
    if (!label)
        return;

    label->setMinimumWidth(0);
    label->setMinimumHeight(0);
    label->setFixedWidth(width);
    label->setFixedHeight(Consts::Ui::row_h);
    label->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}
