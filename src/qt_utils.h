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
#include "types/level_response.h"
#include "types/source_state.h"
#include "types/linedata.h"
#include "types/row_widgets.h"
#include "types/card_options.h"

#include <QLabel>
#include <QFrame>
#include <QMainWindow>
#include <QPointer>
#include <QString>
#include <QVBoxLayout>
#include <QWidget>

#include <map>
#include <mutex>
#include <string>

namespace QtUtils {
    inline std::map<const QFrame*, QLabel*> lufs_val_labels;
    inline std::map<const QFrame*, std::array<QLabel*, Stats::count>> stat_val_labels;

    QMainWindow* get_main_window();

    QString stat_tooltip(uint32_t stat);
    QString stat_key_name(uint32_t stat);

    QString apply_label_style(const QString& color, bool bold = false);
    LineData format_stat(uint32_t stat, const SourceState& s);
    void bind_context_menu(QFrame* card, const CardOptions& options);
    RowWidgets make_row(QWidget* widget, int width, const QString& tooltip = QString());
    QString format_stat_value(uint32_t stat, const SourceState& state);

    void init_dock(QPointer<QWidget>& dock, QPointer<QVBoxLayout>& layout);
    void clear_layout(QLayout* layout);

    void attach_card(QWidget* widget,
                     std::string& name,
                     QString& source,
                     SourceState& state,
                     LevelResponse& result,
                     CardOptions& options,
                     std::mutex& mutex_cards,
                     std::map<std::string, CardWidgets>& mixer_cards,
                     std::map<std::string, CardWidgets>& fallback_cards);

    void update_dock_card(QVBoxLayout* layout,
                          std::string& name,
                          QString& source,
                          SourceState& state,
                          LevelResponse& result,
                          CardOptions& options,
                          std::mutex& mutex_cards,
                          std::map<std::string, CardWidgets>& mixer_cards,
                          std::map<std::string, CardWidgets>& fallback_cards);

    void build_card(QFrame* card,
                    CardWidgets& widget,
                    std::string& name,
                    int width,
                    bool vertical,
                    CardOptions& options);

    void update_card(CardWidgets& widget,
                     SourceState& state,
                     QString& source,
                     LevelResponse& result,
                     int width,
                     bool vertical,
                     std::string& name,
                     CardOptions& options);

    bool is_vertical(QWidget* widget);
    int calc_width(QWidget* widget, bool vertical);
    void configure_label(QLabel* label, int width);

}
