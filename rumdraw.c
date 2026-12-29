#include "globals.h"
#include "trapaux.h"
#include "tacmode.h"
#include "dorep.h"
#include "blt.h"
#include "torches.h"
#include "caux.h"

#include "debug.h"

#include "tos_compat.h"

// Transfer data for one sprite (16x16 pixels) from bit to stor
// - bit[] is standard Atari bitplane format, i.e. one scanline of pixels
//   for each of the four bitplanes, then move on to the next line.
// - stor[] is in the GEM format for udpat(), which is 16 consecutive lines 
//   for bitplane 0, then 16 for bitplane 1, etc.
void trans(sprite_t *bit, int16_t *stor)
{
  // 4 bitplanes
  for (int bitplane = 0; bitplane < 4; bitplane++) {
    // 16 lines
    for (int line = 0; line < 16; line++) {
      stor[line + (16 * bitplane)] = bit->data[(4 * line) + bitplane];
    }
  }
}

// Each room has 2 preset fill styles, comprising a pattern index, a fill style, and a colour.
// k could be one of these styles or the value 2 indicating a solid-filled background colour (0).
void setfill(int k)
{
  room_data_t *r = &new_rumdata[crum];

  if (k == FILL_TYPE_SOLID_BG) {
    // Clear background with pattern 1 (solid fill), colour 0 (background)
    vsf_interior(handle, 1);
    vsf_color(handle, 0);
    return;
  }

  int pattern = r->room_bg[k].room_bg_pattern;
  int style = r->room_bg[k].room_bg_style;
  int colour = r->room_bg[k].room_bg_colour;

  vsf_color(handle, colour);

  if (pattern != 0xff) {
    vsf_interior(handle, pattern);
    vsf_style(handle, style);
  } else {
    int16_t crudbuf[64];

    trans(&fillpic[style], crudbuf);
    
    // Install 4 bitplanes from crudbuf to the AES pattern buffer
    vsf_udpat(handle, crudbuf, 4);

    // User-defined style = 4
    vsf_interior(handle, 4);
  }
}

// Erase 16 text lines from (1, 1) to (1, 16)
void rumclear()
{
  debug_printf("> rumclear()\n");
  for (int i = 1; i < 17; i++) {
    vs_curaddress(handle, i, 1);
    v_eeol(handle);
  }
  undorep();
}

// just normal abs()
int abs(int x)
{
  return x < 0 ? -x : x;
}

void fillsq(int x, int y)
{
  int16_t pxy[4];
  pxy[0] = 16 * x;
  pxy[1] = 16 * y;
  pxy[2] = pxy[0] + 15;
  pxy[3] = pxy[1] + 15;
  
  // VDI filled rectangle
  vr_recfl(handle, pxy);
}

void rumdraw(char *pan)
{
  int top;
  int i, j, k;

  debug_printf("> rumdraw()\n");  
  check_curmon("rumdraw start");

  debug_printf("Welcome to room %d\n", crum);

  // c must be uint8_t or else we'll crash
  uint8_t *c;
  curmon2_t *new_c;
  room_object_t *object;

  // uint8_t *r = rumdata[crum];
  room_data_t *new_r = &new_rumdata[crum];

  // Set up room data by copying from rundata[crum][] to crumobj[]
  // Do 13 times, for a maximum of 13 objects in each room
  for (i = 0; i < 13; i++) {

    object = &crumobj[i + 1]; // 1 to 13

    // Copy 9 bytes from rumdata into crumobj[i + 1] 0..8, which is all of the crumobj object
    // for (j = 0; j < 9; j++) {
    //   //*(c + j) = *(r + 31 + (9 * i) + j);
    //   //c[j] = r[31 + (9 * i) + j];
    //   c[j] = new_r->object[i].unknown[j];
    // }
    memcpy(object, &new_r->object[i], sizeof(room_object_t));

    if (object->object_id) {
      debug_printf("  Room contains object: %s in position %d\n", obj[object->object_id], i);
      debug_printf("    position: (%d, %d)\n", object->x, object->y);
      if (!object->visible) {
        debug_printf("    (invisible)\n");
      }
      if (object->trap) {
        debug_printf("    (trap %d)\n", object->trap);
      }
      if (object->target) {
        debug_printf("    (target %d)\n", object->target);
      }
    }
  }

  // debug_printf("-- rumdraw did rumdata -> crumobj copies\n");

  // 5 things, 14..18
  for (i = 14; i < 19; i++) {
    object = &crumobj[i];
    // for (j = 0; j < 9; c[(j++]) = 0) {
    // }

    // Blank it out
    // for (j = 0; j < 9; j++) {
    //   c[j] = 0;
    // }
    memset(object, 0, sizeof(room_object_t));
  }

  // debug_printf("-- rumdraw blanked zline\n");

  // This is blanking out the entire zline array
  // for (i = 0; i < 16; i++) {
  //   for (j = 0; j < 8; j++) {
  //     for (k = 0; k < 7; k++) {
  //       zline[i][j][k] = 0;
  //     }
  //   }
  // }
  memset(&zline, 0, sizeof(zline));

  // 25 things, which is all of triglist
  // for(i=0;i<25;triglist[i++] = 0)
  //   ;
  // for (i = 0; i < 25; i++) {
  //   triglist[i] = 0;
  // }
  memset(&triglist, 0, sizeof(triglist));
    
  // objnum = 0;
  // 13 things, 1 to 13
  for (i = 1; i < 14; i++) {
    object = &crumobj[i]; 
    if (object->object_id != 0) {
      // objnum++;
      if (object->trap != 0) {
        triglist[0]++;
        triglist[i] = object->trap;
      }
    }
  }

  // debug_printf("-- rumdraw did triglist setup\n");

  // Inventory traps
  for (i = 0; i < 4; i++) {
    c = curmon[i];
    new_c = &new_curmon2[i];
    
    // Anything that can be picked up (except torch)
    // if (c[45] > 40 && c[45] < 81) {
    if (new_c->player.good_hand > OBJECT_DEAD_EIRIK && new_c->player.good_hand < OBJECT_TORCH) {
      // invtrap(c[45]);
      invtrap(new_c->player.good_hand);
    }
    
    // if (c[46] > 40 && c[46] < 81) {
    if (new_c->player.other_hand > OBJECT_DEAD_EIRIK && new_c->player.other_hand < OBJECT_TORCH) {
      // invtrap(c[46]);
      invtrap(new_c->player.other_hand);
    }
    
    c = invnpc[i];
    
    if (c[0] == 0) {
      continue;
    }

    // Check [1] to [13] for inventory traps
    for (j = 1; j < 14; j++) {
      if (c[j] == 0) {
        continue;
      }
      invtrap(c[j]);
    }
  }

  // debug_printf("-- rumdraw handled inventory traps\n");

  int x, y;

  // Get some coords
  // xold in lower 4 bits
  //int xold = rumdata[crum][0] % 16;
  int xold = new_rumdata[crum].room_oldxy % 16;
  // yold in upper 4 bits
  //int yold = rumdata[crum][0] / 16;
  int yold = new_rumdata[crum].room_oldxy / 16;

  int x1 = xold;
  int y1 = yold;

  //i = 1;
  i = 0;

  int x2, y2;
  do {
    // Get another set of coords from byte 1 onwards up to a maximum of 16
    // x2 = rumdata[crum][i] % 16;
    // y2 = rumdata[crum][i] / 16;
    x2 = new_rumdata[crum].room_unknown_xy[i] % 16;
    y2 = new_rumdata[crum].room_unknown_xy[i] / 16;    

    // Get distance from last coord to this one
    int stepx = x2 - x1;
    int stepy = y2 - y1;

    // 0 stays
    // positive number turns into n/n AKA 1
    // negative number turns into n/-n AKA -1
    stepx = stepx != 0 ? stepx / abs(stepx) : 0;
    stepy = stepy != 0 ? stepy / abs(stepy) : 0;

    // Move toward the target goal (x2, y2) one square at a time, setting zline for this square to 2
    while (x1 != x2 || y1 != y2) {
      zline[x1][y1].type = MAP_SQUARE_TYPE_2;
      x1 += stepx;
      y1 += stepy;
    }

    // Now make this the "previous" coord
    x1 = x2;
    y1 = y2;

    i++;

    // Stop if we return to the original position in r[0].
  
  //} while ((x2 != xold || y2 != yold) && i <= 16); 
  // Changed 16 to 15 due to overflow. The maximum is actually 15 as per the setfill(n) function
  // in rumdraw.c which gives the background pattern offset for n as room data offset
  // 16 + (3 * n) i.e. start offset 16.
  } while ((x2 != xold || y2 != yold) && i <= 15);

  top = -1;
  
  // Iterate over the 8x16 grid
  // j is Y coordinate
  for (j = 0; j < MAP_SIZE_Y; j++) {
    int open = 0;

    // i is X coordinate
    for (i = 0; i < MAP_SIZE_X; i++) {

      // There is one "zline" entry for each square
      zline_t *z = &zline[i][j];
      if (top == -1 && z->type != MAP_SQUARE_TYPE_VOID) {
        top = j;
      }

      // We're looking at the square above to see if it's 2, but THIS square isn't 2.
      if (i > 0 && zline[i - 1][j].type == MAP_SQUARE_TYPE_2 && z->type != MAP_SQUARE_TYPE_2) {
        open = !open;
        
        k = 0;
        while (j - k > 0) {
          if (j == 0) {
            break;
          }
          
          if (k > 0 && zline[i][j - k].type != MAP_SQUARE_TYPE_2) {
            break;
          } else {
            k++;
          }
        }

        if (k == 1) { 
          if (zline[i][j - 1].type != MAP_SQUARE_TYPE_2) {
            open = zline[i][j - 1].type;
          } else {
            open = MAP_SQUARE_TYPE_1;
          }
        } else {
          if (j == k && zline[i][j - k].type == MAP_SQUARE_TYPE_2) {
            open = MAP_SQUARE_TYPE_1;
          } else {
            open = !zline[i][j - k].type;
          }
        }
      }

      if (j == top || j == MAP_SIZE_Y - 1) {
        open = MAP_SQUARE_TYPE_VOID;
      }

      if (z->type != MAP_SQUARE_TYPE_2) {
        z->type = open;
      }
    }   
  }

  // Clear room area maybe
  rumclear();

  // This seems to want to draw in some plain background stuff
  //if (*(r + 30)) {
  if (new_r->is_lit) {

    // We're just doing 0 and 1 - the two types of background tiles for this room.
    // Loop 0 only does something indoors
    // Loop 1 does something both indoors and outdoors
    for (k = 0; k < 2; k++) {
      
      // Set up the AES custom fill pattern using the tile defined in rumdata
      setfill(k);

      // Now we're going to go 8 steps vertically and 16 steps horizontally
      for (j = 0; j < 8; j++) {
        for (i = 0; i < 16; i++) {
          // On the first iteration of the outermost loop, where k is 0, this inner loop
          // only does something if we're inside.

          // I assume zline has ended up with the background tiles in the room that you can 
          // actually see from where you are.
          // Relevant values in [0] here are either 2 or 1
          // ...so 2 - k is either 1 or 0, which are the two fill styles each room could have.
          // Check that:
          // - the current tile is set to the type of tile we're drawing on this pass
          // - AND either we're INSIDE the dungeon, OR we're drawing the 2nd fill style, which 
          // I guess is the only one that's valid outdoors
          if (zline[i][j].type == 2 - k && (!outside || k != 0)) {
            // Draw the background tile using the AES custom fill pattern
            fillsq(i, j);
          }
        }
      }
    }
  } else {
    // or alternately, to just blank the whole map area
    setfill(FILL_TYPE_SOLID_BG);
    for (j = 0; j < 8; j++) {
      for (i = 0; i < 16; i++)
        fillsq(i, j);
      }
  }

  // Erase the final line of the play area grid - to give a little separation between the play area and the scroll.
  int16_t spacer[4] = {0, 127, 255, 127};
  vsf_interior(handle, 1);
  vsf_style(handle, 0);
  vsf_color(handle, 0);
  v_bar(handle, spacer);

  // Not sure what the point of this here is.
  // vsf_interior(handle, 1); // Solid
  // vsf_style(handle, 0);    // Blank (probably colour 1)
  // vsf_color(handle, 0);    // Black colour - not really used?
  v_bar(handle, vxy);   // (255, 0) to (255, 199) - a vertical line between the play area and the menu
  //v_bar(handle, lxy);   // (0, 127) to (244, 128) - a horizontal line 2 pixels high above the text area

  // Draw room objects, and set up zline array
  // 1..13
  for (i = 1; i < 14; i++) {

    // Get object i data
    object = &crumobj[i];

    // if (c[0] != 0) {
    if (object->object_id != 0) {
      int obj_x = object->x;
      int obj_y = object->y;

      if (object->visible) {
        // if (r[30]) {
        if (new_r->is_lit) {
          // Draw the sprite for room object
          blt(&bitmap[object->object_id], obj_x * 16, obj_y * 16);
        }

        zline[obj_x][obj_y].visible_object = i; // put the object ID into position 1
      } else {
        zline[obj_x][obj_y].invisible_object = i; // put the object ID into position 3
      }
    }
  }

  // 5 more bytes in rumdata[crum][148...152]
  // for (i = 148; i < 153; i++) {
  for (i = 0; i < 5; i++) {

    // r[i] but with a better name
    int thing = new_r->room_unknown_3[i];
    
    // we're doing 0..4 now
    if (thing == 0) {
      // Nothing there?
      continue;
    }

    // Now we're going to start on 1, and go up 3 each time. There is a 3-byte structure there.
    // For some reason we're going to keep checking right past the end of the structure into 
    // other unrelated data like background colours.
    // Perhaps let's just limit ourselves to the 5 that we know exist.
    // We're ONLY looking for this in rumdata[0] rather than "r".
    // Probably rumdata[0] is a different data structure!

    // j = 1;
    // while (j < 157 && (rumdata[0][j] != thing || rumdata[0][j + 2] != crum)) {
    j = 0;
    while (j < 52 && (room_zero.unknown2[j].thing_id != thing || room_zero.unknown2[j].room_id != crum)) {
      j += 1;
    }

    // Didn't find the thing we wanted - so kill whatever this thing was.
    //if (j >= 157) {
    if (j >= 52) {
      //r[148 + i] = 0;
      new_r->room_unknown_3[i] = 0;
      continue;
    }

    // Meaning offset 14...18
    //c = crumobj[i - 134];
    object = &crumobj[14 + i];
    // Get some coords
    // x = rumdata[0][j + 1] % 16;
    // y = rumdata[0][j + 1] / 16;
    x = room_zero.unknown2[j].thing_xy % 16;
    y = room_zero.unknown2[j].thing_xy / 16;

    // Now we know the room 0 structure is:
    // 0 - the unknown thing ID
    // 1 - XY coords
    // 2 - room number
    // We may be looking at rumdata[0] as a [52][3] of these. 

    // They've walked off the board apparently
    // if (x > 15 || y > 7) {
    if (x >= MAP_SIZE_X || y >= MAP_SIZE_Y) {
      continue;
    }

    // c is a crumobj
    // c[0] = new_r->room_unknown_3[i];
    // zline[x][y][1] = 14 + i; // 14..18
    // invtrap(c[0]);
    // c[1] = 1;
    // c[2] = 0;
    // c[3] = 0;
    // c[4] = c[0];
    // c[5] = -1;
    // c[6] = x;
    // c[7] = y;
    // c[8] = 1;
    object->object_id = new_r->room_unknown_3[i];
    //zline[x][y][1] = i - 134; // 14..18
    zline[x][y].visible_object = OBJECT_THRONE + i; // 14..18
    invtrap(object->object_id);
    object->movable = 1;
    object->trap = 0;
    object->target = 0;
    object->nmsg = object->object_id;
    object->hide = -1;
    object->x = x;
    object->y = y;
    object->visible = 1;

    //if (rumdata[crum][30]) {
    if (new_rumdata[crum].is_lit) {
      drawsq(x, y);
    }
  }

  if (specbuf.wallfire_turns != 0) {
    x = specbuf.wallfire_xy % 16;
    y = specbuf.wallfire_xy / 16;

    // This is indicating an area of one space around (x, y)
    for(i = x - 1; i < x + 2; i++) {
      for (j = y - 1; j < y + 2; j++) {
        zline_t *z = &zline[i][j];

        if (z->type == MAP_SQUARE_TYPE_1) {
          z->unknown5 += 1;
          z->unknown6 = 1;
          drawsq(i, j);
        }
      }
    }
  }

  // Check all NPCs and monsters
  for (i = 1; i < 12; i++) {
    c = curmon[i];
    new_c = &new_curmon2[i];

    // if (c[0] == 1 && c[30] == crum) {
    if (new_c->monster.in_use == 1 && new_c->monster.current_room == crum) {
      // x1 = c[24];
      // y1 = c[25];
      x1 = new_c->monster.x;
      y1 = new_c->monster.y;

      // j = xmon(c[30], c[4], x1, y1);
      j = xmon(new_c->monster.current_room, new_c->monster.sprite_id, x1, y1);
      
      // if (c[4] == 110) {
      if (new_c->monster.sprite_id == SPRITE_DISCO_QUEEN) {
        // Assign sprite of one of the three types of pedestrian
        int mod = rnd(3);
        c[4] = 116 + mod;
        new_c->monster.sprite_id = SPRITE_PEDESTRIAN_1 + mod;
      }
      
      // if (c[36] == 0) {
      if (new_c->monster.flee == 0) {
        if (zline[x1][y1].monster != 0) {
          c[0] = 0;
          new_c->monster.in_use = 0;
          continue;
        }
      }

      if (*(pan + i - 1) == 1) {
        x1 = rnd(13);
        y1 = rnd(7);

        zline_t *z = &zline[x1][y1];
        k = 0;
        // while (k < 100 && (z->unknown0 != 1 || z->visible != 0 || z->monster != 0)) {
        while (k < 100 && (z->type != MAP_SQUARE_TYPE_1 || z->visible_object != 0 || z->monster != 0)) {
          x1 = rnd(13);
          y1 = rnd(7);
          z = &zline[x1][y1];
          k++;
        }

        if (k == 100) {
          c[0] = 0;
          new_c->monster.in_use = 0;
          continue;
        }

        c[24] = x1;
        c[25] = y1;
        c[36] = 0;

        new_c->monster.x = x1;
        new_c->monster.y = y1;
        new_c->monster.flee = 0;
      }

      c[15] = 8;
      c[16] = 1;
      c[18] = 0;
      c[39] = i;

      new_c->monster.command = ACTION_WAIT;
      new_c->monster.time_until_next_move = 1;
      new_c->monster.last_command = ACTION_NOOP;
      new_c->monster.attack_target = i; // i is just the monster array index

      zline[x1][y1].monster = i;

      drawman(i, c[24], c[25]);

      if (i > 3 && c[31] < 4) {
        mode = 1; 
      }
    }
  }
  check_curmon("rumdraw end");

  debug_printf("< rumdraw()\n");  
  
}
