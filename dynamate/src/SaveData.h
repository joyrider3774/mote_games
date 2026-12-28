#ifndef SAVEDATA_H
#define SAVEDATA_H

void initSaveState();
void saveSaveState();
//every level locked again but the first, the fewest moves forgotten, saved
void resetProgress();

#endif
