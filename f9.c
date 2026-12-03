
#include "globals.h"
#include "startaux.h"
#include "dorep.h"
#include "gemdefs.h"
#include "storsc.h"
#include "caux.h"
#include "cinput.h"
#include "start.h"

#include "f5.h"

// Exit action

int exit_in(int pc)
{
  uint8_t *c = curmon[pc];
  curmon_t *new_c = &new_curmon[pc];
  curmon2_t *ch = &new_curmon2[pc];
  zline_t *z;
  char *w = (pc == 0 ? pname : name[c[3]]);
  int i, j, ret, quit = 0;
  int16_t x, y;

  if (pc > 0 && pc < 4 && curmon[0][15] != 9) {
    prnt("-> %s says 'I cannot abandon you!  I will stay with you!'", w);
    return 0;
  }

  // Anyone other than the player is doing this
  if (pc > 0) {
    c[15] = 8;
    c[16] = curmon[0][16] + 1;

    new_c->command = ACTION_WAIT;
    new_c->time_until_next_move = player->time_until_next_move + 1;

    return 1;
  }

  if (outside) {
    x = c[24];
    y = c[25];

    // -1, 0, 1
    for (i = -1; i < 2; i++) {

      // -1, 0, 1
      for (j = -1; j < 2; j++) {
       
        // if (zline[x + i][y + j].unknown0 == 2 && i * j == 0 && (i != 0 || j != 0)) { 
        if (zline[x + i][y + j].type == MAP_SQUARE_TYPE_2 && i * j == 0 && (i != 0 || j != 0)) { 
          if (i == -1) {
            c[24] = 5;
            c[30] -= 1;

            // That's odd. These must be repurposed while outside.
            new_c->x = 5;
            new_c->current_room--;

            prnt("-> %s goes west...", w);
            quit = 1;
          }

          if (i == 1) {
            c[24] = 1; 
            c[30] += 1;

            new_c->x = 1;
            new_c->current_room++;


            prnt("-> %s goes east...", w);
            quit = 1;
          }

          if (j == -1) {
            c[25] = 5;
            c[30] -= 5;

            new_c->y = 5;
            new_c->current_room -= 5;

            prnt("-> %s goes north...", w);
            quit = 1;
          }

          if (j == 1) {
            c[25] = 1;
            c[30] += 5;

            new_c->y = 1;
            new_c->current_room += 5;

            prnt("-> %s goes south...", w);
            quit = 1;
          }

          if (quit) {
            clrinp();
            c[15] = 8;
            c[16] = 1;
            new_c->command = ACTION_WAIT;
            new_c->time_until_next_move = 1;

            return 1;
          }
        }
      }
    }
  }

  // Quit should always be false here I think, since it would have returned from the 
  // function otherwise.
  if (outside && !quit) {
    error(ERROR_NO_EXIT);
    return 0;
  }

  domsg(5);
  header(w);
  winker = pc+1;
  sgetxy(&x, &y, 0, 0, 0, &ret);
  winker = 0;
  undomsg();
  clrinp();
  
  if (!adjac(0,x,y)) {
    error(ERROR_LOCATION_NOT_ADJACENT);
    return 0;
  }

  z = &zline[x][y];
  
  // if (crumobj[z[1]][3] == 0) {
  if (crumobj[z->visible_object].target == 0) {
    error(ERROR_NO_EXIT);
    return 0;
  }

  c[7] = c[8] = 0;      
  c[9] = z->visible_object;
  // c[10] = crumobj[z[1]][3];
  c[10] = crumobj[z->visible_object].target;
  c[15] = 9;
  c[16] = 6;

  ch->player.target = 0;
  ch->player.target_inventory = 0;
  ch->player.target_object = z->visible_object;
  // ch->player.spell_cast = crumobj[z[1]][3];
  ch->player.spell_cast = crumobj[z->visible_object].target;
  ch->player.command = ACTION_EXIT;
  ch->player.time_until_next_move = 6;

  return 1;
}

int exit_out(int pc)
{
  uint8_t *c = curmon[pc];
  curmon2_t *ch = &new_curmon2[pc];
  // int x = c[24], y = c[25];
  int x = ch->player.x, y = ch->player.y;
  zline_t *z = &zline[x][y];
  
  // Player
  // if (pc == 0 && crumobj[c[9]][5] == -2) {
  if (pc == 0 && crumobj[c[9]].hide == -2) {
    prnt("-> %s finds the exit is locked!", pname);
    c[30] = crum;
    ch->player.current_room = crum;
    return 1;
  }

  z->monster = 0;
  // if (z[5] > 0 || new_rumdata[c[30]].is_lit) {
  if (z->unknown5 > 0 || new_rumdata[ch->player.current_room].is_lit) {
    Vsync();
    storsc(storbuf[pc], 16 * x, 16 * y, 1, addr);
  }

  c[30] = c[10];
  ch->player.current_room = ch->player.spell_cast;

  // if (pc != 0) {
  if (!IS_PLAYER(pc)) {
    z = &zline[c[26]][c[27]];
    // c[30] = crumobj[z[1]][3];
    c[30] = crumobj[z->visible_object].target;
    // ch->player.current_room = crumobj[z[1]][3];
    ch->player.current_room = crumobj[z->visible_object].target;
    
    if (mode) {
      dorep();
    }
    // return ERR_EXIT;
  } else {

  // // Player
  // if (pc == 0) {
    c[34] = 0;
    ch->player.unknown34 = 0;

    if (mode) {
      prnt("-> %s flees!", &pname[0]);
    }

    c[18] = 8;
    ch->player.unknown18 = ACTION_WAIT;
  }

  return ERR_EXIT;
}
