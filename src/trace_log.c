/** 

_////_//////        _//            _/       _// _//   
     _//            _//           _/ //     _/    _// 
     _//            _//          _/  _//    _/     _//
     _//    _/////  _//         _//   _//   _/// _/   
     _//            _//        _////// _//  _/     _//
     _//            _//       _//       _// _/      _/
     _//            _////////_//         _//_//// _// 

   
    * @author prome
    * @date 2025-01-08
    * @copyright
    * Copyright (c) 2025 t-lab
    * 
    * history
    * 2025-01-08 : prome : first release

**/

#include "trace_log.h"

//-------------------------------------------------------------------------------------------------
//  Debug Print
//-------------------------------------------------------------------------------------------------
void msg16_dump(const char *desc, void *addr, int len)
{

	int		i;
	unsigned char   buff[17 * 2];
	unsigned short *pc = (uint16_t *)addr;

	// Output description if given.
	if (desc != NULL) {
		printf("  -------------------------------------------------------------------------------------\n");
		SET_VT_GREEN();
		printf("%s:\n", desc);
		SET_VT_RESET();
		printf("  -------------------------------------------------------------------------------------\n");
		printf("        ");
		for (i = 0; i < 16; i++) {
			printf("%04x ", i * 2);
		}
		printf("\n");
		printf("  -------------------------------------------------------------------------------------\n");
	}

	if (len == 0) {
		printf("  ZERO LENGTH\n");
		return;
	}
	if (len < 0) {
		printf("  NEGATIVE LENGTH: %i\n", len);
		return;
	}

	// Process every byte in the data.
	for (i = 0; i < len; i++) {
		// Multiple of 16 means new line (with line offset).

		if ((i % 16) == 0) {
			// Just don't print ASCII for the zeroth line.
			if (i != 0) {
				printf("  %s\n", buff);
			}

			// Output the offset.
			printf("  %04x ", i * 2);
		}

		// Now the hex code for the specific character.
		printf(BOLDGREEN " %04x" RESET, pc[i]);

	}

	// Pad out last line if not exactly 16 characters.
	while ((i % 16) != 0) {
		printf("   ");
		i++;
	}

	// And print the final ASCII bit.
	printf("  %s\n", buff);
	printf("  -------------------------------------------------------------------------------------\n");
}


//-------------------------------------------------------------------------------------------------
//  Debug Print
//-------------------------------------------------------------------------------------------------
void msg_dump(const char *desc, void *addr, int len)
{

	int	    i;
	unsigned char  buff[17];
	unsigned char *pc = (unsigned char *)addr;

	// Output description if given.	
	printf("  ------------------------------------------------------------------------\n");
	printf("  %s:\n", desc);
	printf("  ------------------------------------------------------------------------\n");
	printf("        ");
	for (i = 0; i < 16; i++) {
		printf("%02x ", i);
	}
	printf("\n");
	printf("  ------------------------------------------------------------------------\n");
	

	if (len == 0) {
		printf("  ZERO LENGTH\n");
		return;
	}
	if (len < 0) {
		printf("  NEGATIVE LENGTH: %i\n", len);
		return;
	}

	// Process every byte in the data.
	for (i = 0; i < len; i++) {
		// Multiple of 16 means new line (with line offset).

		if ((i % 16) == 0) {
			// Just don't print ASCII for the zeroth line.
			if (i != 0) {
				printf("  %s\n", buff);
			}

			// Output the offset.
			printf("  %04x ", i);
		}

		// Now the hex code for the specific character.
		printf(" %02x", pc[i]);

		// And store a printable ASCII character for later.
		if ((pc[i] < 0x20) || (pc[i] > 0x7e)) {
			buff[i % 16] = '.';
		} else {
			buff[i % 16] = pc[i];
		}
		buff[(i % 16) + 1] = '\0';
	}

	// Pad out last line if not exactly 16 characters.
	while ((i % 16) != 0) {
		printf("   ");
		i++;
	}

	// And print the final ASCII bit.
	printf("  %s\n", buff);
	printf("  ------------------------------------------------------------------------\n");
}
