static void mockLog(DWORD t, DWORD& lt) {
    if (t - lt < 200) return;
    lt = t; FILE* f = fopen("log.txt", "a"); if (!f) return; fprintf(f, "%lu", t);
    for (auto& ic : icons) fprintf(f, " | st%d (%.0f,%.0f) neve %.0f", (int)ic.st, ic.s->x, ic.s->y, ic.s->total());
    fprintf(f, " | SCI"); for (size_t i = 0; i < W.skiers.size(); i++) fprintf(f, " %d:%.0f", W.skiers[i].st, W.skiers[i].x);
    fprintf(f, " | fiocchi %zu\n", W.fl.size()); fclose(f);
}
