#ifndef HEXCELL_H
#define HEXCELL_H

#pragma once

struct HexCell {
    int owner = 0;    // 0 = empty, 1 = player1, 2 = player2
    int q, r;

    HexCell(int qq, int rr) : owner(0), q(qq), r(rr) {}
};

#endif //HEXCELL_H
