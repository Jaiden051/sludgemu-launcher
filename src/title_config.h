#pragma once

#include <QString>

// What a title's MicrosoftGame.Config says about it. Only ever read: nothing is written to a title's folder.
struct TitleConfig {
    QString path; // what sludgemu is given: the package folder, or the executable that was picked
    QString folder;
    QString name;
    QString title_id; // empty if the config names none
    QString version;
    QString publisher;
    QString store_id;
    QString executable; // full path, whether or not it exists
    QString splash;     // full path, empty when there is no such file
    QString problem;    // why sludgemu couldn't start it, empty when it can
};

// `path` is a package folder, its MicrosoftGame.Config or an executable in it.
TitleConfig title_config_read(const QString& path);
