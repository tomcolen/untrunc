#include "codec.h"
#include "log.h"
#include <string.h>
#include "avlog.h"

#include <iostream>
using namespace std;
//#include <get_bits.h>


using namespace std;
/* alac is a compressed codec for audio.
 * can be found here: git clone https://github.com/macosforge/alac.git ALAC
 * The header is as such:
 * 3 bits for number of channels.
 * 16 bit unknown skipped (most probably zero),
 * 1 bit has size for output sample size
 * 2 bits number of bytes in the uncompressed stream
 * 1 bit: uncompressed if true
 *

 * next is a 16 bits skipped
 * 4 prediction type
 * 4 prediction quantization
 * 3 rice modified
 * 5 predictor coeff num.
 * * Anyway without parsing it's very probable that the first 24 bits stay exactly the same.
 * so we need to use the sample as a starting point and add a 2x penalty for every different bit.
 */

Match Codec::alacMatch(const unsigned char *start, int maxlength) {

	if(!context)
		throw string("Missing context for alac codec.");

	Match match;

	if(maxlength < 12)
		return match;

	// Keep a conservative signature-only match when FFmpeg private ALAC internals are unavailable.
	if(start[0] == 0 && start[1] == 0 && start[2] == 0)
		return match;

	match.chances = 10000;
	match.length = 0; // unknown length, caller may search for next packet boundary
	return match;
}
