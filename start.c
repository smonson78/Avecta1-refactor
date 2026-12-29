#include <stdarg.h>
#include "tos_compat.h"

#include <gemdos.h>
#include <xbios.h>

#include "gemdefs.h"
#include "globals.h"

#include "startaux.h"
#include "title.h"
#include "fileio.h"
#include "switchru.h"
#include "tacmode.h"
#include "text.h"
#include "mouse_on.h"
#include "mouse_off.h"
#include "curmon.h"
#include "debug.h"

#include "tos_compat.h"

int stinit();

int main()
{
   int old, i, j;
   uint8_t *c = curmon[0];

   debug_printf("Main started\n");

   // Set up initial monster data (the player being monster 0)
   init_curmon();
   check_curmon("start");

   // Clear screen
   printf("\eE");
   
   if (stinit() == 0 || ruminit() == 1) {
      goto end;
   }

   graf_mouse(0, (MFORM *)intin);

   i = title();
   check_curmon("after title screen");

   // If "new game" was chosen at the menu, "new" will be 0.
   new = i == 1 ? 0 : 1;
   specbuf.new = new;

   crum = -1;

   while (i != 0) {
      j = 1;

      switch (i) {
         
      case 1:
         // New Game
         i = init(0);
         break;

      case 2:
         // Restore Game. 2 = load
         check_curmon("before loading save file");
         j = fileio(2);
         if (j == -1) {
            mouse_on();
            form_alert(1, errmsg[ERROR_READ_WRITE_FAILURE]);
            mouse_off();
         }
         i = 0;
         check_curmon("after loading save file");
         break;

      default:
         // Everything other than i == 1 or 2 becomes 0 here. i cannot be 0 at the start of the loop, though.
         // 0 means "quit"
         i = 0;
         break;
      }

      // This is the main loop
      while (i == 0 && j > 0) {
         debug_printf("> in main, the while loop with tacmode in it\n");
         // does this once before Leveth speaks, then again after changing rooms before he speaks the second time.
         i = switchrum();

         if (i > 0) {
            Vsync();
            vbl_animation_off();
            continue;
         }

         i = tacmode();

         Vsync();
         vbl_animation_off();
      }

      switch (i) {
         case -5:
            if ((j = fileio(2)) == -1) {
               mouse_on();
               form_alert(1, errmsg[ERROR_READ_WRITE_FAILURE]);
               mouse_off();
            }

            if (j == 0) {
               mouse_on();
               form_alert(1, errmsg[ERROR_RESTORE_MISMATCH]);
               mouse_off();
            }

            i = 3;
            break;

         /* this is the store game option */            
         case -4:
            if ((j = fileio(1)) == -1) {
               form_alert(1, errmsg[ERROR_READ_WRITE_FAILURE]);
            }

            i = 3;
            break;

         case -2:
            i = 0;
            break;

         case -1:
            i = console();
            break;

         case 1: 
            congratulate();
            i = 0;
            break;

         case 2: /* dungeon switch */
            debug_printf("... dungeon switch\n");
            old = dungeon;
            if (dungeon != 0) {
               c[54] = c[4];
               c[59] = 0;
               // Back up the player's sprite ID when going out into the world map
               // ...this overwrites the magic immunity setting, which is a temporary effect anyway
               player->magic_immunity = player->sprite_id;
               player->dungeon = DUNGEON_NONE;
            } else {
               police = 0;

               // if (c[46] == OBJECT_TORCH) {
               if (player->other_hand == OBJECT_TORCH) {
                  c[46] = 0;
                  player->other_hand = 0;
               }

               c[52] = c[53] = 0;
               c[56] = c[24];
               c[57] = c[25];
               c[55] = crum;
               player->seekshard_imprinted_room = 0;
               player->seekshard_imprinted_xy = 0;
               player->unknown56 = player->x;
               player->unknown57 = player->y;
               player->unknown55 = crum;
            }

            if (loadnew() == 0) {
               mouse_on();
               i = 0;
               form_alert(1, errmsg[ERROR_DISK_SPACE]);
               mouse_off();
               break;
            }

            if (old != 0) {
               c[30] = c[55];
               c[4] = 125;
               c[24] = c[56];
               c[25] = c[57];
               player->current_room = player->unknown55;
               player->sprite_id = SPRITE_PLAYER_SMALL;
               player->x = player->unknown56;
               player->y = player->unknown57;

               outside = 1;
            } else {
               c[4] = c[54];
               c[54] = 0;
               // Now restore the player's original sprite ID. It was backed up in magic_immunity
               // at the point of exiting the last dungeon.
               player->sprite_id = player->magic_immunity;
               player->magic_immunity = 0;

               outside = 0;
            }
            
            i = 3;
            break;

         default:
            i = title();
            break;
         }
   }
end:
   Setpalette(oldpal);
   mouse_on();
   v_clsvwk(handle);
   appl_exit();
   return 0;
}

// Print up to 7 strings on the paper roll
void prnt(char *s1, ...) {
   va_list va_args;
   int per = 0, i = 0, j, l, len = 0, m, lines = 1;
   char buffer[30];

   // Y coords are filled in later
   // Left edge of text area: X: 12
   // Right edge of text area: X: 250
   int16_t pxy[8] = {
      12, 0, 244, 0, 
      12, 0, 244, 0
   };

   int16_t bxy[4] = {
      12, 0, 244, 0
   };

   // Separation between the scroll and display area. Unnecessary and distracting.
   // vsf_interior(handle, 1);
   // vsf_color(handle, 0);
   // v_bar(handle, lxy);

   vsf_interior(handle, 1);
   vsf_color(handle, 1);

   l = strlen(s1);
   col = 2;
   row++;

   mouse_off();
   Vsync();
   vbl_animation_off();

   // Reverse video meaning draw in background colour 0?
   v_rvon(handle);

   // Mark end of scroll area
   // uint16_t mark[4] = {bxy[2], 100, bxy[2], 130};
   // vsf_color(handle, 2);
   // v_bar(handle, mark);
   // vsf_color(handle, 1);

   char *p = NULL;

   va_start(va_args, s1);
   while (l - i > 0) {
      // Debug
      // Bconin(2);

      j = 0;
      while (s1[i] != ' ' && s1[i] != '%' && l - i > 0) {
         buffer[j++] = s1[i];
         i++;
      }

      if (s1[i] == ' ' || l - i == 0 ) { 
         buffer[j] = '\0';
         len = strlen(buffer);
      }

      // Handle a variadic parameter
      if (s1[i] == '%') {
         i++;
         p = va_arg(va_args, char *);
         len = strlen(p);
         if (s1[i + 1] != ' ') {
            per = 1;
         }
      }

      // If we're about to exceed the right edge, move to next line
      if (len + col + per > 41) {
         col = 2;
         lines++;
         row++;
         per = 0;
         Vsync();
      }
      
      per = 0;

      // When we're about the exceed the bottom of the paper:
      if (row > 25) {
         // This has no effect, but was probably supposed to clear the next line.
         //vs_curaddress(handle, 17, 2);
         //printf("                              ");

         // A bar between the game area and the scroll. This is not needed and causes flickering.
         // Interior fill style: solid
         // vsf_interior(handle, 1);
         // vsf_color(handle, 0);
         // v_bar(handle, lxy);

         // It's still 1 from before... so don't need this
         //vsf_interior(handle, 1);

         vsf_color(handle, 1);

         // Move the scroll upward to make more room. Four moves, each being two pixels upwards.
         for (m = 0; m < 4; m++) {
            // The source rectangle is from X=12 to X=244, with the following Y-coords:
            // pxy[1] = 136 - 2 * m;
            // pxy[3] = 199 - 2 * m;
            pxy[1] = 130;
            pxy[3] = 130 + 69;

            // And the dest, 2 pixels higher. Indicating that we'll move up 2 pixels with each loop
            // for a total of 8.
            // pxy[5] = 134 - 2 * m;
            // pxy[7] = 197 - 2 * m;
            pxy[5] = 128;
            pxy[7] = 128 + 69;

            // 3=S-ONLY mode which means replace destination with source
            vro_cpyfm(handle, 3, pxy, &psrc, &pdes);

            // And then draw the bottom edge back in, blank (white).

            // bxy[1] = 198 - 2 * m;
            // bxy[3] = 199 - 2 * m;
            bxy[1] = 198;
            bxy[3] = 199;

            v_bar(handle, bxy);

#if defined TOS_COMPAT
            // Because the PC is way faster
            Vsync();
#endif
         }

         row = 25;
         
         if ((usedline + lines > 7 
            && hold == 1 
            && l - i > 40) 
            || usedline + lines > 8) {

            textsix(1, 204, 8 * 24, 6, "[More]");
            hold = 0;
            usedline = 0;
            vbl_animation_on();
            // Wait for keypress
            Bconin(2);
            Vsync();
            vbl_animation_off();
            lines = 1;

            // Overwrite the "[More]" prompt
            // Pixel position 12,192
            vs_curaddress(handle, 25, 2);
            // 30 characters (240 pixels)
            printf("                              ");
         }
      }

      if (s1[i] == ' ' || l - i == 0) {
         textsix(1, 6 * col, 8 * (row - 1), len, buffer);
      } else {
         textsix(1, 6 * col, 8 * (row - 1), len, p);
         col--;
      }

      col += len + 1;
      i++;
   }
   va_end(va_args);

   // Back to normal colour
   v_rvoff(handle);
   usedline += lines;
   vbl_animation_on();
   mouse_on();
   hold = 1;
}   

int stinit() {
   int i;
   int16_t rgb[3];

   appl_init();
   
   // Dummy values
   int16_t dum1, dum2, dum3, dum4;
   handle = graf_handle(&dum1, &dum2, &dum3, &dum4);

   for (i = 0; i < 10; work_in[i++] = 1)
      ;

   work_in[10] = 2;
   v_opnvwk(work_in, &handle, work_out);
   psrc.fd_w = pdes.fd_w = work_out[0] + 1;
   psrc.fd_h = pdes.fd_h = work_out[1] + 1;
   psrc.fd_wdwidth = pdes.fd_wdwidth = psrc.fd_w>>4;
   psrc.fd_stand = pdes.fd_stand = 1;
   psrc.fd_addr = pdes.fd_addr = (long)0;
   mouse_off();
   vs_curaddress(handle,1,1);

   // Erase to end of screen
   v_eeos(handle);
   // Save palette
   save_palette();

   if (Getrez() != 0) {
      mouse_on();
      form_alert(1,"[1][Reboot in Low Rez!][OK]");
      mouse_off();
      return 0;
   }

   Setpalette(newpal);
   Vsync();
   addr = Logbase();
   vq_extnd(handle, 1, work_out);
   psrc.fd_nplanes = pdes.fd_nplanes = work_out[4];

   // Get default disk drive
   i = Dgetdrv();
   // Create drive letter
   path[0] = 'a' + i;

   // Set colour 0 to black
   num = 1;
   rgb[0] = 0;
   rgb[1] = 0;
   rgb[2] = 0;
   vs_color(handle, 0, rgb);
   Vsync();

   return 1;  
}
