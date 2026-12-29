#pragma once

/** @brief The building blocks of a track. Each starts and ends where another one can continue. */
enum class PieceKind {
    // Flat
    Start,
    Straight,
    Checkpoint,
    Finish,
    Boost,
    CurveLeft,
    CurveRight,
    WideCurveLeft,
    WideCurveRight,
    BendLeft,
    BendRight,

    // From a flat road into a banked curve and back
    BankLeftIn,
    BankedCurveLeft,
    BankLeftOut,
    BankRightIn,
    BankedCurveRight,
    BankRightOut,

    // Slopes: the first piece bends the road up or down, the last one makes it flat again
    UpIn,
    Up,
    UpOut,
    DownIn,
    Down,
    DownOut,

    // Jump: the gap has no road
    Kicker,
    Gap,
    Landing,

    Loop,

    // Behind the finish, closed at its end
    Runout
};
