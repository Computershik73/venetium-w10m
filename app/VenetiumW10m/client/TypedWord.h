// TypedWord.h -- which part of the text sink is still being written.
//
// A keyboard that puts marks on letters already typed (Vietnamese: "a", then
// the tone, makes "á") or offers conversions (pinyin, kana) edits the text
// control it types into. So the sink keeps the word being written, which the
// engine shows as a composition, and gives up only what is finished: all up
// to the last character that is not part of a word.
//
// No Windows in here: tests/typed_word_test.cc runs anywhere.
#pragma once

#include <cstddef>
#include <string>

namespace venetium_w10m::client {

// Letters and digits (VNI writes tones as digits), the apostrophe, and every
// script from Latin-1's letters up to the punctuation block, U+1E00..U+1EFF
// (Vietnamese) included. Not in a word: spaces, punctuation, symbols, emoji,
// and CJK, which is finished once its own composition is.
inline bool IsWordCharacter(wchar_t c) {
  if (c < 0x80) {
    return (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z') ||
           (c >= L'0' && c <= L'9') || c == L'\'';
  }
  return c >= 0xC0 && c < 0x2000 && c != 0xD7 && c != 0xF7;
}

class TypedWord {
 public:
  // What a change of the sink's text means for the engine.
  struct Change {
    std::wstring commit;      // finished text, to insert (may be empty)
    std::wstring word;        // what stays in the sink
    bool composition = false; // |word| is to be shown as the composition
  };

  // The sink now holds |text|; |composing| while an input method has a
  // composition of its own open in it, when none of it is finished.
  Change Update(std::wstring text, bool composing) {
    Change change;
    if (!composing) {
      std::size_t done = text.size();
      while (done > 0 && IsWordCharacter(text[done - 1])) --done;
      // Scripts written without spaces must not compose without end.
      if (text.size() - done > kLongest) done = text.size();
      if (done > 0) {
        change.commit = text.substr(0, done);
        text.erase(0, done);
        word_.clear();  // the commit takes the composition's place
      }
    }
    change.composition = text != word_;
    word_ = text;
    change.word = std::move(text);
    return change;
  }

  // The word is over (a key, a tap, the focus gone): what to insert.
  std::wstring Finish() {
    std::wstring word = std::move(word_);
    word_.clear();
    return word;
  }

  bool Empty() const { return word_.empty(); }
  std::wstring const& Text() const { return word_; }

 private:
  static constexpr std::size_t kLongest = 64;
  std::wstring word_;  // as the engine last heard it
};

}  // namespace venetium_w10m::client
