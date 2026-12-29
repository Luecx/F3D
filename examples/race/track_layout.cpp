#include "track_layout.h"

std::vector<PieceKind> create_track_layout() {
    using P = PieceKind;
    return {
        // Over a hill and through a banked curve
        P::Start, P::Straight, P::Boost, P::UpIn, P::Up, P::UpOut, P::Straight,
        P::BankLeftIn, P::BankedCurveLeft, P::BankLeftOut, P::Checkpoint,
        // Down into the loop
        P::DownIn, P::Down, P::DownOut, P::Boost, P::Straight, P::Loop, P::Straight, P::CurveLeft, P::Checkpoint,
        // Jump
        P::Straight, P::Boost, P::Kicker, P::Gap, P::Landing, P::Straight, P::Straight, P::BendRight, P::BendLeft,
        P::WideCurveLeft, P::BendRight, P::BendLeft, P::Checkpoint,
        // Over a small hill and around the start
        P::Straight, P::UpIn, P::UpOut, P::DownIn, P::DownOut, P::Boost, P::Straight, P::Straight, P::CurveLeft,
        // Up again and on a bridge above the first straight
        P::Straight, P::UpIn, P::Up, P::UpOut,
        P::BankLeftIn, P::BankedCurveLeft, P::BankLeftOut, P::Checkpoint, P::DownIn, P::Down, P::DownOut,
        // Tight curves before the finish
        P::CurveLeft, P::CurveLeft, P::Straight, P::CurveRight, P::Finish, P::Runout
    };
}
