#pragma once

// Shared syntax definitions for Assist's ImGuiColorTextEdit-based editors.
// This file depends only on TextEditor (not Assist Core, a GUI window, or a plugin).
// Both GuiTextEditor and the standalone Assist Test GUI can use it.
#include <TextEditor.h>
#include <string_view>

namespace assist::visual::scene_syntax {

inline const TextEditor::LanguageDefinition& assist_ts() {
    static const TextEditor::LanguageDefinition definition = [] {
        TextEditor::LanguageDefinition lang;
        lang.mName = "Assist scene (.ts)";
        lang.mCaseSensitive = true;
        lang.mAutoIndentation = true;
        lang.mPreprocChar = '\0';
        lang.mSingleLineComment = "//";
        lang.mCommentStart = "/*";
        lang.mCommentEnd = "*/";
        using P = TextEditor::PaletteIndex;
        lang.mTokenRegexStrings = {
            {R"(@[A-Za-z_][A-Za-z_0-9]*)", P::Preprocessor}, // @plugins, @assist, @sofa...
            {R"(//.*)", P::Comment},
            {R"(/\*.*?\*/)", P::Comment},
            {R"("(\\.|[^"\\])*")", P::String},
            {R"('(\\.|[^'\\])*')", P::String},
            {R"(\b(true|false|null|undefined|new|const|let|var|import|export|from|as|return|function|if|else)\b)", P::Keyword},
            {R"([+-]?[0-9]+(\.[0-9]+)?([eE][+-]?[0-9]+)?)", P::Number},
            {R"([A-Za-z_$][A-Za-z_$0-9]*)", P::Identifier},
            {R"([{}()\[\],;:=.<>+\-*/])", P::Punctuation}
        };
        return lang;
    }();
    return definition;
}

inline const TextEditor::LanguageDefinition& sofa_xml() {
    static const TextEditor::LanguageDefinition definition = [] {
        TextEditor::LanguageDefinition lang;
        lang.mName = "SOFA XML scene";
        lang.mCaseSensitive = true;
        lang.mAutoIndentation = true;
        lang.mPreprocChar = '\0';
        lang.mCommentStart = "<!--";
        lang.mCommentEnd = "-->";
        using P = TextEditor::PaletteIndex;
        lang.mTokenRegexStrings = {
            {R"(<!--.*?-->)", P::Comment},
            {R"(<\/?[A-Za-z_][A-Za-z_0-9:.-]*)", P::Keyword}, // node / component tags
            {R"([A-Za-z_][A-Za-z_0-9:.-]*(?=\s*=))", P::KnownIdentifier}, // attributes
            {R"("(\\.|[^"\\])*")", P::String},
            {R"('(\\.|[^'\\])*')", P::String},
            {R"([+-]?[0-9]+(\.[0-9]+)?)", P::Number},
            {R"([=<>/])", P::Punctuation}
        };
        return lang;
    }();
    return definition;
}

inline const TextEditor::LanguageDefinition& for_extension(std::string_view extension) {
    return extension == ".xml" || extension == ".scn" || extension == ".flow"
        ? sofa_xml() : assist_ts();
}

} // namespace assist::visual::scene_syntax
