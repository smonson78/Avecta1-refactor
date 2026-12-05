#include "globals.h"
#include "trapres.h"
#include "caux.h"
#include "debug.h"

// TRIGger TRap
// ...not sure about the OL part of the name

/* pc = character in room which triggered trap */
void trigtrol(int pc)
{
  int j, l, flag, type, i, x1, y1, hold = 0, x, y;
  uint8_t trapvec;
  curmon2_t *new_c = &new_curmon2[pc];
  uint8_t *inv;
  trap_t *t;

  check_curmon("trigtrol start");

  /* triglist[0] gives the number of traps in room */
  if (triglist[0] == 0) { 
    // No traps here, don't bother checking
    return;
  }

  // Coordinates of the character
  // x = c[24];
  // y = c[25];
  x = new_c->monster.x;
  y = new_c->monster.y;

  for (i = 1; i < 25; i++) {
    if (triglist[i] == 0) {
      continue;
    }

    trapvec = triglist[i];
    t = &trigval[trapvec];

    // Bit field
    type = t->conditions;

    x1 = t->location % 16;
    y1 = t->location / 16;

    // Flag indicating consqeuences will happen for triggering the trap
    flag = 1;

    // This is a 5-bit bitfield
    for (j = 1; j < 32; j <<= 1) {

      if (j & type) {
        switch (j) {

          // Bit 0 set: trap is only set off if victim is on the same square
          case TRAP_TYPE_SAME_SQUARE:
            // if (c[24] != x1 || c[25] != y1) {
            if (new_c->monster.x != x1 || new_c->monster.y != y1) {
              flag = 0;
            }
            break;

          // Bit 1 set: trap is only set off if on an adjacent square to the victim 
          case TRAP_TYPE_ADJACENT_SQUARE:
            if (!adjac(pc, x1, y1)) {
              flag = 0;
            }
            break;

          // Bits 2 or 3 set: monsters don't set the trap off and some other logic here
          case TRAP_TYPE_OBJECT_HELD:
          case TRAP_TYPE_OBJECT_NOT_HELD:

            // Monsters don't set off these traps
            // if (pc > 3) {
            if (IS_MONSTER(pc)) {
              flag = 0;
              break;
            }

            // Playable characters:
            inv = invnpc[pc];    
            for (l = 1; l < 11; l++) {
              if (inv[l] == t->inventory_object) {
                // ...the player is holding the trapped object in inventory
                hold = 1;
                break;
              }
            }

            // if (c[45] == t[4] || c[46] == t[4]) {
            if (new_c->player.good_hand == t->inventory_object || new_c->player.other_hand == t->inventory_object) {
              // ...the player is holding the trapped object in hand
              hold = 1;
            }
            
            if ((j == TRAP_TYPE_OBJECT_HELD && hold == 0) || (j == TRAP_TYPE_OBJECT_NOT_HELD && hold == 1)) {
              // For trap & 4, trap triggers if the object is held.
              // For trap & 8, trap triggers if the object is NOT held.
              flag = 0;
            }
            break;

          // Bit 4 set:
          case TRAP_TYPE_COMMAND_ON_OBJECT:
            // if (c[15] != t[3]) {
            if (new_c->monster.command != t->action) {
              flag = 0;
            }
            
            // if (t[2] != 0 && c[9] != t[2]) {
            if (t->object != 0 && new_c->monster.target_object != t->object) {
              flag = 0;
            }

            // if (t[4] != 0 && c[8] != t[4]) {
            if (t->inventory_object != 0 && new_c->monster.target_inventory != t->inventory_object) {
              flag = 0;
            }

            break;
        }
      }
    }

    if (flag) {
      // trapres(pc, t[5], x, y);
      trapres(pc, t->type, x, y);
    }
  }

  check_curmon("trigtrol end");
}
