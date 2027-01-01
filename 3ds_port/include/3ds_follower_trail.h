/* The companion's memory of the player's way, kept in map coordinates (3ds_port, with a host test).
 *
 * Every frame the companion compares the player's coordinates with those it saw last; when the tile the player left (previousCoords)
 * is the one seen last, the player took a step and the tile is added to the trail; otherwise the player was moved (a warp, a jump)
 * and the companion hides until the next step.
 *
 * A seamless map connection (route to route) changes the coordinate frame under all of this: the game subtracts the camera's shift from
 * every object event, the player's and the companion's among them. The seen coordinates and the trail must be moved by the same
 * amount, or the next step looks like a jump and the companion vanishes until the player's following step. */
#ifndef CTR_FOLLOWER_TRAIL_H
#define CTR_FOLLOWER_TRAIL_H

/* 1 when the player's last step began on the tile seen last (so it is a step to follow), 0 when the player was moved. */
static inline int CtrFollowerTrail_Continues(int prevX, int prevY, int seenX, int seenY)
{
    return prevX == seenX && prevY == seenY;
}

/* The game's own move of object events for a camera update: coordinates -= (dx, dy). Applied to the tiles of the trail that are
 * in use and to the coordinates seen last. */
static inline void CtrFollowerTrail_Shift(short *trailX, short *trailY, unsigned count, short *seenX, short *seenY, int dx, int dy)
{
    unsigned i;

    for (i = 0; i < count; i++)
    {
        trailX[i] = (short)(trailX[i] - dx);
        trailY[i] = (short)(trailY[i] - dy);
    }
    *seenX = (short)(*seenX - dx);
    *seenY = (short)(*seenY - dy);
}

/* What the companion does about the oldest tile of its trail. */
enum { CTRF_NONE = 0, CTRF_HOLD, CTRF_WALK, CTRF_JUMP, CTRF_PLACE };

/* The direction (the game's: 1 south, 2 north, 3 west, 4 east) of a move by one tile; 0 no move, -1 farther than one tile. */
static inline int CtrFollowerTrail_Direction(int dx, int dy)
{
    if (dx == 0 && dy == 0)
        return 0;
    if ((dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy) != 1)
        return -1;
    return dx > 0 ? 4 : dx < 0 ? 3 : dy > 0 ? 1 : 2;
}

/* dir: the direction from the companion to trail[0]. ledge: that tile is a ledge jumped over in that direction. A ledge is no place to
 * stand: the companion waits before it (HOLD, nothing used) until the player leaves the tile they landed on, then jumps over it to that
 * tile (JUMP, two tiles used). used: how many tiles of the trail the move takes. */
static inline int CtrFollowerTrail_Plan(const short *trailX, const short *trailY, unsigned count, int dir, int ledge, int *used)
{
    *used = 0;
    if (count == 0)
        return CTRF_NONE;
    if (dir > 0 && ledge)
    {
        if (count < 2)
            return CTRF_HOLD;
        if (CtrFollowerTrail_Direction(trailX[1] - trailX[0], trailY[1] - trailY[0]) == dir)
        {
            *used = 2;
            return CTRF_JUMP;
        }
    }
    *used = 1;
    return dir == 0 ? CTRF_NONE : dir < 0 ? CTRF_PLACE : CTRF_WALK;
}

/* 0 the walk's pace, 1 the run's, 2 faster than a run. One tile in the trail is keeping up; more is being behind (after a ledge), and
 * the companion then goes one pace faster than the player until it has caught up. */
static inline int CtrFollowerTrail_Speed(int running, unsigned count)
{
    int speed = (running ? 1 : 0) + (count > 1 ? 1 : 0) + (count > 3 ? 1 : 0);

    return speed > 2 ? 2 : speed;
}

/* The picture of a Pokemon of the field that stands still (the companion, a visible wild), as HeartGold's: its two pictures of the
 * direction it faces take turns, 16 frames each. frame: the image its object shows (0-2 standing south, north, west; 3-8 their steps). */
static inline unsigned CtrFollowerTrail_RestFrame(unsigned frame, unsigned clock)
{
    unsigned facing = frame < 3 ? frame : (frame - 3) / 2;

    if (frame > 8)
        return frame;
    return clock & 16 ? 3 + facing * 2 : facing;
}

#endif
