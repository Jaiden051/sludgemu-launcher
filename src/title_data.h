#pragma once

#include <QString>

// sludgemu keeps a title's saves, storage and shader cache in <data root>\<title id>\. Titles without an id
// share one folder. Empty if the id can't be a folder's name.
QString title_data_dir(const QString& data_root, const QString& title_id);

// Empties a title's shader cache: the folder is moved aside at once and deleted in the background, as it can
// hold a great many files. False, with nothing changed, if there is none or it is in use.
bool shader_cache_purge(const QString& title_dir, QString* error);
// Goes on deleting, in the background, what an earlier purge moved aside and didn't finish.
void shader_cache_sweep(const QString& title_dir);
