// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (C) 2025 TheKodeToad <TheKodeToad@proton.me>
 *  Copyright (C) 2022 Tayou <git@tayou.org>
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#pragma once

#include <QDialog>

#include <translations/TranslationsModel.h>
#include <QTextCursor>

class QTextCharFormat;
class SettingsObject;

namespace Ui {
class AppearanceWidget;
}

class AppearanceWidget : public QWidget {
    Q_OBJECT

   public:
    // NOTE: loadThemeSettings needs to be called separately
    explicit AppearanceWidget(bool simple, QWidget* parent = 0);
    virtual ~AppearanceWidget();

   public:
    void applySettings();
    void loadSettings();
    void loadThemeSettings();
    void retranslateUi();

   private:
    void applyIconTheme(int index);
    void applyWidgetTheme(int index);
    void applyCatTheme(int index);

    void onCustomBackgroundToggled(bool enabled);
    void onChooseBackgroundColor();
    void onBackgroundColorEdited();
    void applyCustomBackgroundColor();
    void updateBackgroundColorPreview();

    void onCustomTextToggled(bool enabled);
    void onChooseTextColor();
    void onTextColorEdited();
    void applyCustomTextColor();
    void updateTextColorPreview();

    void applyColorSetting(const QString& setting, bool enabled, const QString& value);

    void updateGithubCatColorState();
    void onGithubCatColorToggled(bool enabled);
    void onChooseGithubCatColor();
    void onGithubCatColorEdited();
    void applyGithubCatColor();
    void updateGithubCatColorPreview();

    void updateConsolePreview();
    void updateCatPreview();

    Ui::AppearanceWidget* m_ui;
    bool m_themeSettingsLoaded = false;
    QTextCharFormat m_defaultFormat;
    bool m_themesOnly;
};
