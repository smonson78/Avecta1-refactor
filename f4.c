#include "globals.h"
#include "gemdefs.h"
#include "rumdraw.h"
#include "torches.h"
#include "start.h"
#include "blt.h"
#include "storsc.h"
#include "caux.h"

#include "debug.h"
#include "tos_compat.h"

int move_in(int pc)
{
  debug_printf("> move_in()\n");
  check_curmon("pre-move_in");
  
  uint8_t *c = curmon[pc];
  curmon_t *new_c = &new_curmon[pc];
  int x, y;

  c[22] = c[24];
  c[23] = c[25];
  c[15] = 4;
  c[16] = c[11] > 0 ? c[11] : 1;
  new_c->last_position_x = new_c->x;
  new_c->last_position_y = new_c->y;
  new_c->command = ACTION_MOVE;
  new_c->time_until_next_move = new_c->speed > 0 ? new_c->speed : 1;

  // nextxy(c[24], c[25], c[26], c[27], c[24], c[25], &x, &y);
  nextxy(new_c->x, new_c->y, 
    new_c->dest_x, new_c->dest_y, 
    new_c->x, new_c->y, &x, &y);

  // if (x - c[24] != 0 && y - c[25] != 0) {
  if (x - new_c->x != 0 && y - new_c->y != 0) {
    c[16] += c[16] / 2;
    new_c->time_until_next_move += new_c->time_until_next_move / 2;
  }

  c[28] = x;
  c[29] = y;
  c[7] = 0;
  c[8] = 0;
  c[9] = 0;

  new_c->move_to_x = x;
  new_c->move_to_y = y;
  
  if (pc < 4) {
    player_t *p = &players[pc];
    p->target = 0;
    p->target_inventory = 0;
    p->target_object = 0;
  } else {
    // Maybe this is limited to characters only
    new_c->target2 = 0;
    new_c->target_inventory = 0;
    new_c->target_object = 0;
  }

  check_curmon("i4");
  debug_printf("< i4()\n");

  return ERR_SUCCESS;
}

int move_out(int pc)
{
  debug_printf("> move_out()\n");
  uint8_t *c = curmon[pc];
  curmon_t *new_c = &new_curmon[pc];
  zline_t *z;
  char id, *w;
  int flag, xroll, yroll, i;
  // int xnow = c[24], ynow = c[25];
  int xnow = new_c->x, ynow = new_c->y;
  int x = new_c->move_to_x;
  int y = new_c->move_to_y;
  int j;
  int light = new_rumdata[crum].is_lit;

  // The target square:
  z = &zline[x][y];

  id = crumobj[z->visible_object].object_id;
  w = (pc == 0 ? &pname[0] : name[curmon[pc][3]]);

  // if (z->unknown0 != 1 || (id < 41 && id > 0) || z->monster != 0) {
  if (z->type != MAP_SQUARE_TYPE_1 || (OBJECT_BLOCKS_MOVEMENT(id) && id > 0) || z->monster != 0) {
    // i = curmon[z->monster][3];
    i = new_curmon2[z->monster].monster.name_id;

    if (IS_CHARACTER(pc) && z->monster != 0 && pc != z->monster) {
      // Check for "the" prefix
      // if (z->monster > 3 && i != MONSTER_NAME_MELKTHROP) {
      if (NEEDS_DEFINITE_ARTICLE(z->monster)) {
        prnt("-> The %s blocks %s!", name[i], w);
      } else {
        prnt("-> %s blocks %s!", name[i], w);
      }
    }

    return ERR_SUCCESS;
  }

  // if (pc > 0 && z->monster == 0 && x == curmon[0][24] && y == curmon[0][25]) {
  if (!IS_PLAYER(pc) && z->monster == 0 && x == player->x && y == player->y) {
    return ERR_SUCCESS;
  }

  // if (pc == 0) {
  if (IS_PLAYER(pc)) {
    // if (c[18] != 4) {
    if (new_c->unknown18 != 4) {
      prnt("-> %s moves...", &pname[0]);
    }

    c[18] = 4;
    new_c->unknown18 = ACTION_MOVE;
  }

  xroll = 2 * (x - xnow) / (1 + outside);
  yroll = 2 * (y - ynow) / (1 + outside);
  z = &zline[xnow][ynow];
  Vsync();
  vbl_animation_off();
  x = 16 * xnow;
  y = 16 * ynow;

  if (!light && z->unknown5 == 0) {
    flag = 1;
  } else {
    flag = 0;
  }

  // if (!light && zline[c[28]][c[29]].unknown5 == 0) {
  if (!light && zline[new_c->move_to_x][new_c->move_to_y].unknown5 == 0) {
    // if (pc < 4) {
    if (IS_CHARACTER(pc)) {
      // drawsq(c[28], c[29]);
      drawsq(new_c->move_to_x, new_c->move_to_y);
    } else {
      z->monster = 0;
      
      if (z->unknown5 > 0) {
        drawsq(xnow, ynow);
      }

      c[24] = c[28];
      c[25] = c[29];
      new_c->x = new_c->move_to_x;
      new_c->y = new_c->move_to_y;

      // zline[c[24]][c[25]].monster = pc;
      zline[new_c->x][new_c->y].monster = pc;

      return ERR_SUCCESS;
    }
  }

  for (i = 1; i < 9 + 8 * outside; i++) {
    x += xroll;
    y += yroll;

    if (outside) {
      // Slow the game speed down by waiting for 3 VBLs instead of the usual 1
      for (j = 0; j < 2; j++) {
        Vsync();
      }
    }
    Vsync();

    if (i > 1 || pc < 4 || !flag) {
      storsc(storbuf[pc], x - xroll, y - yroll, 1, addr); /* restores the screen */
    }

    storsc(storbuf[pc], x, y, 0, addr);

    blt(&bitmap[c[4]], x, y);
  }

  c[34] = 0;
  c[35] = 0;
  c[24] = c[28];
  c[25] = c[29];
  new_c->unknown34 = 0;
  new_c->stink_lines = 0;
  new_c->x = new_c->move_to_x;
  new_c->y = new_c->move_to_y;

  z->monster = 0; /* reset the zline array to reflect move */

  zline[c[24]][c[25]].monster = pc;

  if (pc < 4) {
    setlite(pc, c[24] - xnow, c[25] - ynow);
  }

  if (!light && z->unknown5 == 0) {
    setfill(FILL_TYPE_SOLID_BG);
    fillsq(xnow, ynow);
  }

  if (z->unknown6) {
    blt(&bitmap[132], 16 * xnow, 16 * ynow);
  }

  Vsync();
  vbl_animation_on();

  // if (c[28] == c[26] && c[29] == c[27]) {
  if (new_c->move_to_x == new_c->dest_x && new_c->move_to_y == new_c->dest_y) {
    return 1; /* since the move is complete */
  }

  // nextxy(c[22], c[23], c[26], c[27], c[24], c[25], &x, &y);
  nextxy(new_c->last_position_x, new_c->last_position_y, 
    new_c->dest_x, new_c->dest_y, new_c->x, new_c->y, &x, &y);

  c[16] = c[11] > 0 ? c[11] : 1;
  new_c->time_until_next_move = new_c->speed > 0 ? new_c->speed : 1;

  // if (x - c[24] != 0 && y - c[25] != 0) {
  if (x - new_c->x != 0 && y - new_c->y != 0) {
    c[16] += c[16] / 2;
    new_c->time_until_next_move += new_c->time_until_next_move / 2;
  }

  c[28] = x;
  c[29] = y;
  new_c->move_to_x = x;
  new_c->move_to_y = y;

  check_curmon("move_out");

  return ERR_FAILURE; /* the move is not complete otherwise */

  // I think returning 0 here causes the game to keep making moves until reaching the destination.
}
