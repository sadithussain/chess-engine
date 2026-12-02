#ifndef CASTLING_RIGHTS_H
#define CASTLING_RIGHTS_H

/**
 * The castling rights still available to one side.
 *
 * kingSide stays true until the king or the h-file rook moves, or that rook is
 * captured. queenSide stays true until the king or the a-file rook moves, or
 * that rook is captured. A true right is not by itself enough to castle; the
 * path also has to be clear and safe.
 */
struct CastlingRights {
  bool kingSide;
  bool queenSide;
};

#endif // CASTLING_RIGHTS_H