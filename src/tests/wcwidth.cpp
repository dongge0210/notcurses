#include "main.h"
#include <notcurses/ncport.h>

TEST_CASE("Windows wcwidth") {
#ifdef _WIN32
  auto cp = [](unsigned v) { return static_cast<wchar_t>(v); };
  SUBCASE("ASCII and control characters") {
    CHECK(1 == nc_wcwidth(L'A'));
    CHECK(1 == nc_wcwidth(L' '));
    CHECK(-1 == nc_wcwidth(L'\n'));
    CHECK(-1 == nc_wcwidth(L'\x7f'));
  }

  SUBCASE("East Asian wide characters count as two columns") {
    CHECK(2 == nc_wcwidth(cp(0x4E2D))); // CJK han
    CHECK(2 == nc_wcwidth(cp(0x52A0))); // CJK han
    CHECK(2 == nc_wcwidth(cp(0x901F))); // CJK han
    CHECK(2 == nc_wcwidth(cp(0x3042))); // hiragana
    CHECK(2 == nc_wcwidth(cp(0xAC00))); // hangul
    CHECK(2 == nc_wcwidth(cp(0xFF21))); // fullwidth A
  }

  SUBCASE("Narrow glyphs stay one column") {
    CHECK(1 == nc_wcwidth(cp(0x2500))); // box drawing horizontal
    CHECK(1 == nc_wcwidth(cp(0x2502))); // box drawing vertical
    CHECK(1 == nc_wcwidth(cp(0x00B0))); // degree sign
    CHECK(1 == nc_wcwidth(cp(0x2588))); // full block
  }

  SUBCASE("Combining marks have zero width") {
    CHECK(0 == nc_wcwidth(cp(0x0300))); // combining grave
    CHECK(0 == nc_wcwidth(cp(0x200B))); // zero width space
  }

  SUBCASE("String width matches terminal columns") {
    const wchar_t name[] = {L'M', L'a', L'x', cp(0x52A0), cp(0x901F),
                            L'.', L'e', L'x', L'e', L'\0'};
    CHECK(11 == nc_wcswidth(name, sizeof(name) / sizeof(name[0])));
    const wchar_t control[] = L"a\nb";
    CHECK(-1 == nc_wcswidth(control, sizeof(control) / sizeof(control[0])));
  }
#endif
}
