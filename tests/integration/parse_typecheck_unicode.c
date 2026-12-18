/**
 * TEST: Parsing and typechecking of unicode string literals and char literals.
 *
 * Checks unit sizes, plain ASCII, 2-byte UTF-8 chars, 3-byte UTF-8 chars,
 * 4-byte UTF-8 chars, proper sizes of all UTF ecnoded strings, escape sequences,
 * concatenation, character constants.
 */
_Static_assert(sizeof(u'a') == 2, "char16_t is 2 bytes");
_Static_assert(sizeof(U'a') == 4, "char32_t is 4 bytes");
_Static_assert(sizeof(L'a') == 2 || sizeof(L'a') == 4, "wchar_t is 2 or 4 bytes");

// ASCII chars.
_Static_assert(sizeof("")       == 1, "empty narrow");
_Static_assert(sizeof("abc")    == 4, "abc narrow");
_Static_assert(sizeof(L"")      == 1 * sizeof(L'a'), "empty wide");
_Static_assert(sizeof(L"abc")   == 4 * sizeof(L'a'), "abc wide");
_Static_assert(sizeof(u8"abc")  == 4,  "abc u8");
_Static_assert(sizeof(u"abc")   == 8,  "abc u: 4 units * 2");
_Static_assert(sizeof(U"abc")   == 16, "abc U: 4 units * 4");

// 2-byte UTF chars.
_Static_assert(sizeof("é")      == 3, "é narrow: C3 A9 + NUL");
_Static_assert(sizeof(u8"é")    == 3, "é u8");
_Static_assert(sizeof(u"é")     == 4, "é u: 1 unit + NUL");
_Static_assert(sizeof(U"é")     == 8, "é U: 1 unit + NUL");
_Static_assert(sizeof(L"é")     == 2 * sizeof(L'a'), "é wide: 1 unit + NUL");

// 3-byte UTF chars.
_Static_assert(sizeof("日")      == 4,  "日 narrow: E6 97 A5 + NUL");
_Static_assert(sizeof(u"日")     == 4,  "日 u: 1 unit + NUL");
_Static_assert(sizeof(U"日")     == 8,  "日 U");
_Static_assert(sizeof("日本語")  == 10, "3 CJK chars narrow");
_Static_assert(sizeof(u"日本語") == 8,  "3 CJK chars u");

// 4-byte UTF chars.
_Static_assert(sizeof("😀")     == 5,  "emoji narrow");
_Static_assert(sizeof(u8"😀")   == 5,  "emoji u8");
_Static_assert(sizeof(u"😀")    == 6,  "emoji u: 2 units + NUL");
_Static_assert(sizeof(U"😀")    == 8,  "emoji U: 1 unit + NUL");
_Static_assert(sizeof(L"😀")    == (sizeof(L'a') == 2 ? 6 : 8), "emoji wide");
_Static_assert(sizeof(u"😀😁")  == 10, "two emoji u");

// Each escape is one unit.
_Static_assert(sizeof("\n\t\\\"\'\?\a\b\f\r\v") == 12, "simple escapes");
_Static_assert(sizeof("\0")      == 2, "octal 0");
_Static_assert(sizeof("\101")    == 2, "octal 3 digits");
_Static_assert(sizeof("\1012")   == 3, "octal stops after 3 digits");
_Static_assert(sizeof("\x41")    == 2, "hex");
_Static_assert(sizeof("\x041")   == 2, "hex leading zero still one escape");
_Static_assert(sizeof(L"\x1234") == 2 * sizeof(L'a'), "wide hex unit");
_Static_assert(sizeof(U"\x12345678") == 8, "U hex unit, full 32 bits");

// \u and \U encode a code point; \x does not.
_Static_assert(sizeof("\u00E9")      == 3, "\\u00E9 narrow = 2 bytes");
_Static_assert(sizeof("\xE9")        == 2, "\\xE9 narrow = 1 raw byte");
_Static_assert(sizeof("\U0001F600")  == 5, "\\U emoji narrow = 4 bytes");
_Static_assert(sizeof(u"\U0001F600") == 6, "\\U emoji u = surrogate pair");
_Static_assert(sizeof(U"\U0001F600") == 8, "\\U emoji U = 1 unit");

// The three UCNs allowed below U+00A0.
_Static_assert(sizeof("\u0024\u0040\u0060") == 4, "$ @ ` allowed as UCN");

// Concatenation.
_Static_assert(sizeof("ab" "cd")    == 5, "narrow concat");
_Static_assert(sizeof("\xE9" "F")   == 3, "hex escape ends at literal end");
_Static_assert(sizeof("\1" "23")    == 4, "octal escape ends at literal end");
_Static_assert(sizeof("a" L"b")     == 3 * sizeof(L'a'), "narrow + L = wide");
_Static_assert(sizeof(L"a" "b")     == 3 * sizeof(L'a'), "L + narrow = wide");
_Static_assert(sizeof("a" u"b" "c") == 8,  "narrow + u = u");
_Static_assert(sizeof("😀" U"😀")   == 12, "each piece re-encoded to UTF-32");
_Static_assert(sizeof(u8"é" "é")    == 5,  "u8 + narrow");

// Plain character constant has type int.
_Static_assert(sizeof('a') == sizeof(int), "'a' is int");

_Static_assert('a'    == 0x61, "ascii");
_Static_assert('\0'   == 0,    "nul");
_Static_assert('\n'   == 10,   "newline");
_Static_assert('\''   == 0x27, "quote");
_Static_assert('"'    == 0x22, "unescaped double quote is fine in ''");
_Static_assert('\101' == 'A',  "octal");
_Static_assert('\x41' == 'A',  "hex");

// Signedness of plain char: '\xBC' is (int)(char)0xBC.
_Static_assert('\xBC' == ((char)-1 < 0 ? -68 : 188), "char signedness");
_Static_assert('\377' == ((char)-1 < 0 ? -1 : 255),  "octal 377");

// wide/u/U values are the unit value.
_Static_assert(L'é'          == 0xE9,       "L é");
_Static_assert(u'é'          == 0xE9,       "u é");
_Static_assert(u'日'         == 0x65E5,     "u CJK fits one unit");
_Static_assert(U'😀'         == 0x1F600,    "U emoji");
_Static_assert(U'\U0001F600' == 0x1F600,    "U \\U emoji");
_Static_assert(u'\u00E9'     == 0xE9,       "u \\u");
_Static_assert(u'\xFFFF'     == 0xFFFF,     "u max hex");
_Static_assert(U'\xFFFFFFFF' == 0xFFFFFFFF, "U max hex");
