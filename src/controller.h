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

#pragma once

#include "consts.h"
#include "types/card_widget.h"
#include "types/source_state.h"
#include "types/stats.h"
#include "types/lufs_range.h"

#include <obs-frontend-api.h>
#include <obs-module.h>

#include <QObject>
#include <QPoint>
#include <QPointer>
#include <QVBoxLayout>
#include <QWidget>

#include <atomic>
#include <cstdint>
#include <map>
#include <mutex>
#include <string>
#include <vector>

class QMainWindow;
class QTimer;

class Controller : public QObject {
    Q_OBJECT

public:
    explicit Controller(QObject* parent = nullptr);
    ~Controller() override;

    void on_audio_data(obs_source_t* source, const struct audio_data* data, bool muted);
    void set_auto_adjust(const std::string& name, bool checked);
    void set_stat(uint32_t bit, bool enabled);
    void show_menu(const QPoint& pos);
    void shutdown();

private:
    void tick();
    void remove_cards(const std::vector<std::string>& keep);
    QWidget* find_mixer_target(const std::string& name, const QString& qname, QMainWindow* window, bool force_scan);

    static void on_frontend_event(enum obs_frontend_event event, void* param);
    static void on_source_rename(void* param, calldata_t* data);
    void rename_source(const std::string& prev, const std::string& next);

    QTimer* timer = nullptr;
    QPointer<QWidget> dock;
    QPointer<QVBoxLayout> layout;
    LufsRange lufs_range;
    bool stopped = false;
    bool force_rebuild = false;
    int rescan_countdown = 0;

    std::atomic<uint32_t> stat_mask{Stats::all};

    std::mutex mutex_hooks;
    std::map<std::string, obs_source_t*> hooked;

    std::mutex mutex_states;
    std::map<std::string, SourceState> states;

    std::mutex mutex_cards;
    std::map<std::string, CardWidgets> mixer_cards;
    std::map<std::string, QPointer<QWidget>> mixer_targets;
    std::map<std::string, CardWidgets> fallback_cards;
};
