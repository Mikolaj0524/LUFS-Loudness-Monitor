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

#define DISPLAY_NAME "LUFS Loudness Monitor"

#include "controller.h"

#include <obs-module.h>
#include <plugin-support.h>

#include <QApplication>

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE(PLUGIN_NAME, "en-US")

MODULE_EXPORT const char* obs_module_name()
{
    return DISPLAY_NAME;
}

MODULE_EXPORT const char* obs_module_description()
{
    return DISPLAY_NAME;
}

Controller* controller = nullptr;

bool obs_module_load()
{
    if (!QApplication::instance()) {
        obs_log(LOG_WARNING, "QApplication instance can not be null");
        return false;
    }

    controller = new Controller();

    obs_log(LOG_INFO, "plugin loaded successfully (version %s)", PLUGIN_VERSION);

    return true;
}

void obs_module_unload()
{
    if (controller) {
        delete controller;
        controller = nullptr;
    }

    obs_log(LOG_INFO, "plugin unloaded");
}
