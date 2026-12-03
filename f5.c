#include "tos_compat.h"

#include "globals.h"
#include "caux.h"
#include "cinput.h"
#include "start.h"
#include "startaux.h"
#include "text.h"

#include "f4.h"
#include "f5.h"

/****************************************************************************/
/* I5() initializes a DRAG/Eat function.  Clicking in the room gives a     */
/* move function.  The character can drop something from the inventory      */
/* while holding something else but he gets a significant time penalty.     */
/****************************************************************************/

void header(char *string);

int drag_eat_in(int pc)
{
  int self = 0, ret, time;
  int16_t x, y;
  int object, top = 0, bot = 0, type;
  uint8_t *c = curmon[pc];
  curmon2_t *ch = &new_curmon2[pc];
  char scratch[18];
  char *w = (pc == 0 ? pname : name[c[3]]);

  // Only works indoors
  if (outside) {
    return 0;
  }

  if (invnpc[pc][0] == 0 ) {
    type = 0;
  } else {
    top = 3;
    bot = 2 + listinv(pc, scratch);
    type = 1;
  }

  if (type == 0) {
    header(w);
  } else {
    header("Eat");
    prhand(pc);
  }

  if (!type) {
    domsg(7);
  }

  winker = pc + 1;
  sgetxy(&x, &y, type, top, bot, &ret);
  if (!type) {
    undomsg();
  }
  winker = 0;
  clrinp();

  if ((type == 1 && ret == 0) || type == 0) { /* this is a drag option */

    // Check to see if the player clicked on themselves:
    // if (x == c[24] && y == c[25]) { /* going for an eat in hand */
    if (x == ch->player.x && y == ch->player.y) { /* going for an eat in hand */
      // if (c[45] == 0 && (c[46] == 0 || c[46] == OBJECT_TORCH)) {
      if (ch->player.good_hand == 0 && (ch->player.other_hand == 0 || ch->player.other_hand == OBJECT_TORCH)) {
        error(ERROR_NOTHING_IN_HAND);
        return 0;
      }

      if (c[45] != 0 && c[46] != 0 && c[46] != OBJECT_TORCH) {
        self = error(ERROR_WHICH_HANDS_OBJECT);
      } else {
        // self = c[45] == 0 ? 2 : 1;
        self = ch->player.good_hand == 0 ? 2 : 1;
      }

      c[8] = c[44 + self];
      c[10] = 1;
      c[15] = 5;
      c[16] = 4;
      ch->player.target_inventory = self == 1 ? ch->player.good_hand : ch->player.other_hand;
      ch->player.spell_cast = 1;
      ch->player.command = ACTION_DRAG_EAT;
      ch->player.time_until_next_move = 4;

      return 1;
    }  /* now continue with drag */

    // What is on that square?
    object = zline[x][y].visible_object;
    if (object == 0) {
      error(ERROR_NO_OBJECT);
      return 0;
    }

    // if (crumobj[object][1] < 0) {
    if (crumobj[object].movable < 0) {
      error(ERROR_IMMOVABLE_OBJECT);
      return 0;
    }

    if (!adjac(pc, x, y)) {
      error(ERROR_OBJECT_NOT_ADJACENT);
      return 0;
    }

    // if (c[45] > 0 && c[46] > 0) {
    if (ch->player.good_hand > 0 && ch->player.other_hand > 0) {
      error(ERROR_HANDS_FULL);
      return 0;
    }

    c[7] = c[8] = c[10] = 0;
    c[9] = object;
    ch->player.target = 0;
    ch->player.target_inventory = 0;
    ch->player.spell_cast = 0;
    ch->player.target_object = object;

    // Let the user select the location on the map
    header(w);
    domsg(TARGET_PLACE);
    winker = pc + 1;
    sgetxy(&x, &y, 0, 0, 0, &ret);
    undomsg();
    winker = 0;

    if (!lom(pc, x, y)) {
      error(ERROR_PATH_BLOCKED);
      return 0;
    }

    c[5] = x;
    c[6] = y;
    c[15] = 5;
    ch->player.action_dest_x = x;
    ch->player.action_dest_y = y;
    ch->player.command = ACTION_DRAG_EAT;

    // if (object > 0 && crumobj[object][0] < 41) {
    // if (object > 0 && crumobj[object].object_id < OBJECT_BROADSWORD) {
    // object is always non-zero
    // object IDs below the broadsword are large enough to block your movement
    if (crumobj[object].object_id < OBJECT_BROADSWORD) {
      // time = 3 * (c[50] - weight[crumobj[object][0]]);
      time = 3 * (ch->player.physical_strength - weight[crumobj[object].object_id]);
    } else {
      time = 5;
    }

    time = time < 1 ? 4 : time;
    time = time > 20 ? 20 : time;
    c[16] = time;
    c[34] = 0;
    ch->player.time_until_next_move = time;
    ch->player.unknown34 = 0;

    return 1;
  } else {
    c[8] = scratch[ret];
    c[10] = 1;
    c[15] = 5;
    c[16] = 6;

    ch->player.target_inventory = scratch[ret];
    ch->player.spell_cast = 1;
    ch->player.command = ACTION_DRAG_EAT;
    ch->player.time_until_next_move = 6;
  }

  return 1;
}

/*****************************************************************************/
/* This is Drag/eat  out function.                                           */
/*****************************************************************************/

int drag_eat_out(int pc)
{
  uint8_t *c = curmon[pc];
  zline_t *z;
  curmon2_t *ch = &new_curmon2[pc];
  // char *w, *w1 = (pc == 0 ? &pname[0] : name[c[3]]);
  char *w, *w1 = (pc == 0 ? &pname[0] : name[ch->monster.name_id]);
  // int flag = 1, x1, y1, x2, y2, j = c[10], x = c[5], y = c[6], k;
  int flag = 1, x1, y1, x2, y2;
  int j = ch->player.spell_cast;
  int x = ch->player.action_dest_x;
  int y = ch->player.action_dest_y;
  int k;

  if (!handman(pc, c[8], c[9], !j)) {
    return 1;
  }

  if (j == 1) {
    // w = obj[c[8]];
    w = obj[ch->player.target_inventory];

    // if (eats[c[8] - 40] == 0) {
    if (eats[ch->player.target_inventory - 40] == 0) {
      prnt("-> %s attempts to consume the %s, but such a thing is clearly impossible!  "
        "It is apparent that %s is becoming a little strange.", w1, w, w1);

      c[8] = 0;
      ch->player.target_inventory = 0;

      return 1;
    } else {
      prnt("-> %s swallows the %s!", w1, w);

      // if (c[8] != c[45] && c[8] != c[46]) {
      if (ch->player.target_inventory != ch->player.good_hand && ch->player.target_inventory != ch->player.other_hand) {
        // takeout(pc, c[8]);
        takeout(pc, ch->player.target_inventory);
      }
      
      if (c[8] == c[45]) {
        c[45] = 0;
        ch->player.good_hand = 0;
      } else if (c[8] == c[46]) {
        c[46] = 0;
        ch->player.other_hand = 0;
      }

      return 1;
    }
  }
   
  if (j == 0) {
    j = c[9];
    // x = crumobj[j][6];
    // y = crumobj[j][7];
    x = crumobj[j].x;
    y = crumobj[j].y;
    if (!adjac(pc, x, y)) {
      return 1;
    }

    // k = crumobj[j][0];
    k = crumobj[j].object_id;

    if (k < 41 && weight[k] < 0) {
      prnt("-> %s attempts to drag the %s, but that is impossible!", w1, obj[k]);
      return 1;
    }

    if (k < 41 && c[50] + rnd(3) < weight[k]) {
      flag = 1; 
      prnt("-> %s is unable to budge the %s.", w1, obj[k]);
    } else {  
      if (c[24] == c[5] && c[25] == c[6]) {
        return 1;
      }

      nextxy(c[24], c[25], c[5], c[6], c[24], c[25], &x1, &y1);
      x2 = x + x1 - c[24];
      y2 = y + y1 - c[25];
      z = &zline[x2][y2];

      // if (z->unknown0 != 1 || z->visible != 0 || (z->monster > 0 && z->monster != pc) ||
      if (z->type != MAP_SQUARE_TYPE_1 || z->visible_object != 0 || (z->monster > 0 && z->monster != pc) ||
        // (curmon[0][24] == x2 && curmon[0][25] == y2 && pc != 0) ) {
        (player->x == x2 && player->y == y2 && pc != 0) ) {
        flag = 1;
        // prnt("-> The %s which %s is moving is blocked!", obj[crumobj[j][0]], w1);
        prnt("-> The %s which %s is moving is blocked!", obj[crumobj[j].object_id], w1);
      } else {
        c[26] = c[5];
        c[27] = c[6];
        ch->player.dest_x = ch->player.action_dest_x;
        ch->player.dest_y = ch->player.action_dest_y;

        flag = 1;  
        
        if (move_in(pc)) {
          flag = move_out(pc);
          c[9] = j;
          ch->player.target_object = j;

          move(j, 0, x2, y2);
        }

        c[15] = 5;
        ch->player.command = ACTION_DRAG_EAT;

        if (!flag) {
          if (k < 41) {
            c[16] += 4 - c[50] + weight[k];
            ch->player.time_until_next_move += 4 - ch->player.physical_strength + weight[k];
          }

          c[16] = (c[16] < 0 ? 1 : c[16]);
          // FIXME this is uint8_t! not signed
          ch->player.time_until_next_move = ch->player.time_until_next_move < 0 ? 1 : ch->player.time_until_next_move;
        }
      }
    }
  }

  return flag;
}


void header(char *string)
{
  int i = strlen(string);
  
  v_rvon(handle);
  vs_curaddress(handle, 1, 33);
  printf("        ");
  v_rvoff(handle);

  vsf_interior(handle, 0);
  vsf_style(handle, 0);
  vsf_color(handle, 0);
  i = (11 - i) / 2;
  textsix(1, 260 + 6 * i, 1, strlen(string), string);
}

// Display the contents of one hand in the top right of the screen
void print_one_hand(uint16_t object_id, uint16_t y) {
  char scratch[12];  

  if (object_id != 0) {
    sprintf(scratch, "%s", obj[object_id]);
  } else {
    sprintf(scratch, "%s", "Empty");
  }
  textsix(1, 260, 9 + 8 * y, strlen(scratch), scratch);
}

// Display the contents of both hands in the top right of the screen
void prhand(int pc)
{
  player_t *p = &players[pc];
  int i;

  v_rvon(handle);
  for (i = 2; i <= 3; i++) {
    vs_curaddress(handle, i, 33);
    printf("        ");
  }
  v_rvoff(handle);

  print_one_hand(p->good_hand, 0);
  print_one_hand(p->other_hand, 1);
}

int handman(int pc, int inv, int rum, int flag)
{
  uint8_t *c = curmon[pc];
  curmon2_t *ch = &new_curmon2[pc];

  char *w1 = (pc == 0 ? pname : name[c[3]]);
  int l;	

  if (rum != 0 || (flag == 1 && inv != c[45] && inv != c[46]) ) {
    if (c[45] > 0 && c[46] > 0) {
      l = c[46] != OBJECT_TORCH ? 1 : 0;
      
      if (putaway(pc, c[45 + l]) == 0 && pc != 3) {
        error(ERROR_INVENTORY_TOO_FULL);
        return 0;
      }

      if (inv != 0 && pc != 3) {
        prnt("-> %s puts away the %s in order to handle the %s.",
          w1, obj[c[45+l]], obj[inv]);
      }
      if (rum != 0 && pc != 3) {
        prnt("-> %s puts away the %s to free a hand.", w1, obj[c[45+l]]);
      }

      c[45 + l] = 0;
      if (l == 0) {
        ch->player.good_hand = 0;
      } else {
        ch->player.other_hand = 0;
      }
    }
  }
  return 1;
}
