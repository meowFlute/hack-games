/* What mcu-max needs of the standard library */
#ifndef MCU_MAX_HACK_STRING_H
#define MCU_MAX_HACK_STRING_H

static inline char *strcpy(char *to, const char *from)
{
	char *p = to;

	while ((*p++ = *from++) != 0)
		;
	return to;
}

#endif
