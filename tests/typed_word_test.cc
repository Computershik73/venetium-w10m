// Tests of client/TypedWord.h against a model of the engine: a field with
// committed text and a composition after it.
//   c++ -std=c++20 -Wall -Werror -o typed_word_test tests/typed_word_test.cc
#include "../app/VenetiumW10m/client/TypedWord.h"

#include <cstdio>

using venetium_w10m::client::TypedWord;

namespace {

int failures = 0;

struct Field {
  TypedWord typed;
  std::wstring sink, committed, composition;
  int commits = 0;

  // The keyboard makes the sink's text |text|.
  void Sink(std::wstring const& text, bool composing = false) {
    sink = text;
    Sync(composing);
    Sync(composing);  // the control reports its own changes too
  }
  void Sync(bool composing) {
    auto change = typed.Update(sink, composing);
    if (!change.commit.empty()) {
      committed += change.commit;
      composition.clear();
      ++commits;
      sink = change.word;
    }
    if (change.composition) composition = change.word;
  }
  void Type(std::wstring const& more) { Sink(sink + more); }
  void Finish() {
    committed += typed.Finish();
    composition.clear();
    sink.clear();
  }
  std::wstring Shown() const { return committed + composition; }
};

void Check(bool ok, const char* what) {
  if (!ok) ++failures;
  std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
}

}  // namespace

int main() {
  {
    Field f;
    f.Type(L"t"); f.Type(L"i"); f.Type(L"e");
    f.Sink(L"ti\u00EA");        // ee
    f.Sink(L"ti\u1EBF");        // s
    f.Type(L"n"); f.Type(L"g");
    Check(f.committed.empty() && f.composition == L"ti\u1EBFng",
          "a mark replaces the letter it is put on");
    f.Type(L" ");
    Check(f.committed == L"ti\u1EBFng " && f.composition.empty() &&
              f.sink.empty() && f.commits == 1,
          "a space finishes the word, once");
    f.Type(L"V"); f.Sink(L"Vi\u1EC7t"); f.Finish();
    Check(f.Shown() == L"ti\u1EBFng Vi\u1EC7t", "a key or a tap finishes it");
  }
  {
    Field f;
    f.Type(L"a"); f.Type(L"b"); f.Sink(L"a"); f.Sink(L"");
    Check(f.Shown().empty() && f.typed.Empty() && f.commits == 0,
          "deleting the whole word leaves nothing");
  }
  {
    Field f;
    f.Sink(L"a1");
    Check(f.commits == 0, "a digit does not end a word (VNI)");
    f.Sink(L"\u00E1");
    Check(f.Shown() == L"\u00E1", "VNI's digit becomes the tone");
  }
  {
    Field f;
    f.Type(L"google."); f.Type(L"com");
    Check(f.committed == L"google." && f.composition == L"com",
          "punctuation ends a word and the rest goes on");
  }
  {
    Field f;
    f.Sink(L"ni hao", true);
    Check(f.commits == 0 && f.composition == L"ni hao",
          "an open composition is never cut, spaces or not");
    f.Sink(L"\u4F60\u597D", false);
    Check(f.committed == L"\u4F60\u597D" && f.composition.empty(),
          "converted CJK is finished when its composition ends");
  }
  {
    Field f;
    f.Sink(L"\xD83D\xDE00");
    Check(f.committed == L"\xD83D\xDE00", "an emoji goes in whole");
  }
  {
    Field f;
    f.Sink(std::wstring(65, L'\u0E01'));
    Check(f.committed.size() == 65, "a word without end is cut");
  }
  std::printf("%d failed\n", failures);
  return failures != 0;
}
