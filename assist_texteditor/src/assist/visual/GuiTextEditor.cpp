#if defined(__clang__)
#pragma clang diagnostic ignored "-Wkeyword-macro"
#endif

#include <string>
#include <vector>
#include <array>
#include <memory>
#include <unordered_set>
#include <unordered_map>
#include <map>
#include <regex>

//////////////////////////////////////////////////////
/////Evil hack to access private members            //
/////Redefine all the private members as public !!! //
//////////////////////////////////////////////////////

#define private public
#define protected public
#include <cstdint>
#include <TextEditor.h>
TextEditor::Coordinates hack_GetSelectionStart(const TextEditor & ed) { return ed.mState.mSelectionStart; }
TextEditor::Coordinates hack_GetSelectionEnd(const TextEditor & ed) { return ed.mState.mSelectionEnd; }

#undef protected
#undef private



#include <assist/visual/GuiTextEditor.h>
#include <assist/visual/custom_gui/CustomGUIFactory.h>


static bool TokenizeCStyleString(const char * in_begin, const char * in_end, const char *& out_begin, const char *& out_end)
{
    if (in_begin == nullptr || in_begin >= in_end)
        return false;

    const char * p = in_begin;

    if (*p == '"')
    {
        p++;

        while (p < in_end)
        {
            // handle end of string
            if (*p == '"')
            {
                out_begin = in_begin;
                out_end = p + 1;
                return true;
            }

            // handle escape character for "
            if (*p == '\\' && p + 1 < in_end && p[1] == '"')
                p++;

            p++;
        }
    }

    return false;
}

static bool TokenizeCStyleCharacterLiteral(const char * in_begin, const char * in_end, const char *& out_begin, const char *& out_end)
{
    if (in_begin == nullptr || in_begin >= in_end)
        return false;

    const char * p = in_begin;

    if (*p == '\'')
    {
        p++;

        // handle escape characters
        if (p < in_end && *p == '\\')
            p++;

        if (p < in_end)
            p++;

        // handle end of character literal
        if (p < in_end && *p == '\'')
        {
            out_begin = in_begin;
            out_end = p + 1;
            return true;
        }
    }

    return false;
}

static bool TokenizeCStyleIdentifier(const char * in_begin, const char * in_end, const char *& out_begin, const char *& out_end)
{
    if (in_begin == nullptr || in_begin >= in_end)
        return false;

    const char * p = in_begin;

    if ((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') || *p == '_')
    {
        p++;

        while ((p < in_end) && ((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') || (*p >= '0' && *p <= '9') || *p == '_'))
            p++;

        out_begin = in_begin;
        out_end = p;
        return true;
    }

    return false;
}

static bool TokenizeCStyleNumber(const char * in_begin, const char * in_end, const char *& out_begin, const char *& out_end)
{
    if (in_begin == nullptr || in_begin >= in_end)
        return false;

    const char * p = in_begin;

    const bool startsWithNumber = *p >= '0' && *p <= '9';

    if (*p != '+' && *p != '-' && !startsWithNumber)
        return false;

    p++;

    bool hasNumber = startsWithNumber;

    while (p < in_end && (*p >= '0' && *p <= '9'))
    {
        hasNumber = true;

        p++;
    }

    if (hasNumber == false)
        return false;

    bool isFloat = false;
    bool isHex = false;
    bool isBinary = false;

    if (p < in_end)
    {
        if (*p == '.')
        {
            isFloat = true;

            p++;

            while (p < in_end && (*p >= '0' && *p <= '9'))
                p++;
        }
        else if (*p == 'x' || *p == 'X')
        {
            // hex formatted integer of the type 0xef80

            isHex = true;

            p++;

            while (p < in_end && ((*p >= '0' && *p <= '9') || (*p >= 'a' && *p <= 'f') || (*p >= 'A' && *p <= 'F')))
                p++;
        }
        else if (*p == 'b' || *p == 'B')
        {
            // binary formatted integer of the type 0b01011101

            isBinary = true;

            p++;

            while (p < in_end && (*p >= '0' && *p <= '1'))
                p++;
        }
    }

    if (isHex == false && isBinary == false)
    {
        // floating point exponent
        if (p < in_end && (*p == 'e' || *p == 'E'))
        {
            isFloat = true;

            p++;

            if (p < in_end && (*p == '+' || *p == '-'))
                p++;

            bool hasDigits = false;

            while (p < in_end && (*p >= '0' && *p <= '9'))
            {
                hasDigits = true;

                p++;
            }

            if (hasDigits == false)
                return false;
        }

        // single precision floating point type
        if (p < in_end && *p == 'f')
            p++;
    }

    if (isFloat == false)
    {
        // integer size type
        while (p < in_end && (*p == 'u' || *p == 'U' || *p == 'l' || *p == 'L'))
            p++;
    }

    out_begin = in_begin;
    out_end = p;
    return true;
}

static bool TokenizeCStylePunctuation(const char * in_begin, const char * in_end, const char *& out_begin, const char *& out_end)
{
    if (in_begin == nullptr || in_begin >= in_end)
        return false;

    (void)in_end;

    switch (*in_begin)
    {
    case '[':
    case ']':
    case '{':
    case '}':
    case '!':
    case '%':
    case '^':
    case '&':
    case '*':
    case '(':
    case ')':
    case '-':
    case '+':
    case '=':
    case '~':
    case '|':
    case '<':
    case '>':
    case '?':
    case ':':
    case '/':
    case ';':
    case ',':
    case '.':
        out_begin = in_begin;
        out_end = in_begin + 1;
        return true;
    }

    return false;
}

namespace assist::visual {

static const TextEditor::LanguageDefinition& languageDefinition_XML()
{
    static bool inited = false;
    static TextEditor::LanguageDefinition langDef;

    if (!inited)
    {
        static const char* const keywords[] =
            {
                "xml",
                "version",
                "encoding",
                "standalone"
            };

        for (auto& k : keywords)
            langDef.mKeywords.insert(k);

        langDef.mTokenize =
            [](const char* in_begin,
               const char* in_end,
               const char*& out_begin,
               const char*& out_end,
               TextEditor::PaletteIndex& paletteIndex) -> bool
        {
            paletteIndex = TextEditor::PaletteIndex::Max;

            // sécurité absolue
            if (in_begin == nullptr || in_end == nullptr || in_begin >= in_end)
            {
                out_begin = in_end;
                out_end = in_end;
                paletteIndex = TextEditor::PaletteIndex::Default;
                return true;
            }

            // skip spaces
            while (in_begin < in_end)
            {
                unsigned char c = static_cast<unsigned char>(*in_begin);

                if (!isascii(c) || !isblank(c))
                    break;

                ++in_begin;
            }

            if (in_begin >= in_end)
            {
                out_begin = in_end;
                out_end = in_end;
                paletteIndex = TextEditor::PaletteIndex::Default;
                return true;
            }

            //------------------------------------------
            // =
            //------------------------------------------
            if (*in_begin == '=')
            {
                out_begin = in_begin;
                out_end = in_begin + 1;
                paletteIndex = TextEditor::PaletteIndex::Punctuation;
                return true;
            }

            //------------------------------------------
            // String
            //------------------------------------------
            if (*in_begin == '"')
            {
                out_begin = in_begin;

                const char* p = in_begin + 1;

                while (p < in_end)
                {
                    if (*p == '\\' &&
                        (p + 1) < in_end)
                    {
                        p += 2;
                        continue;
                    }

                    if (*p == '"')
                    {
                        ++p;
                        break;
                    }

                    ++p;
                }

                // chaîne non fermée => coloration jusqu'à la fin
                out_end = p;
                paletteIndex = TextEditor::PaletteIndex::String;
                return true;
            }

            //------------------------------------------
            // Commentaire <!-- -->
            //------------------------------------------
            if (*in_begin == '<' &&
                (in_begin + 3) < in_end &&
                in_begin[1] == '!' &&
                in_begin[2] == '-' &&
                in_begin[3] == '-')
            {
                out_begin = in_begin;

                const char* p = in_begin + 4;

                while ((p + 2) < in_end)
                {
                    if (p[0] == '-' &&
                        p[1] == '-' &&
                        p[2] == '>')
                    {
                        p += 3;
                        out_end = p;
                        paletteIndex = TextEditor::PaletteIndex::Comment;
                        return true;
                    }

                    ++p;
                }

                // commentaire non fermé
                out_end = in_end;
                paletteIndex = TextEditor::PaletteIndex::Comment;
                return true;
            }

            //------------------------------------------
            // Tag <xxx
            //------------------------------------------
            if (*in_begin == '<')
            {
                out_begin = in_begin;

                const char* p = in_begin + 1;

                while (p < in_end)
                {
                    if (*p == '>' ||
                        *p == '/' ||
                        isblank(static_cast<unsigned char>(*p)))
                        break;

                    ++p;
                }

                out_end = p;
                paletteIndex = TextEditor::PaletteIndex::Keyword;
                return true;
            }

            //------------------------------------------
            // défaut
            //------------------------------------------
            out_begin = in_begin;
            out_end = in_begin + 1;
            paletteIndex = TextEditor::PaletteIndex::Default;
            return true;
        };

        langDef.mCommentStart = "<!--";
        langDef.mCommentEnd = "-->";
        langDef.mSingleLineComment = "";

        langDef.mCaseSensitive = true;
        langDef.mAutoIndentation = true;
        langDef.mName = "XML";

        inited = true;
    }

    return langDef;
}

static const TextEditor::LanguageDefinition& languageDefinition_Python() {
    static bool inited = false;
    static TextEditor::LanguageDefinition langDef;

    if (!inited)
    {
        static const char* const keywords[] = {
            "def", "class", "if", "elif", "else", "while", "for", "in", "try", "except",
            "finally", "with", "as", "return", "import", "from", "pass", "break",
            "continue", "lambda", "yield", "global", "nonlocal", "assert", "raise",
            "del", "not", "or", "and", "is", "None", "True", "False"
        };

        for (auto& k : keywords)
            langDef.mKeywords.insert(k);

        static const char* const identifiers[] = {
            "print", "len", "range", "int", "str", "float", "list", "dict",
            "set", "tuple", "open", "input", "type", "isinstance", "enumerate",
            "zip", "map", "filter", "sum", "min", "max", "abs", "sorted"
        };

        for (auto& k : identifiers)
        {
            TextEditor::Identifier id;
            id.mDeclaration = "Built-in function";
            langDef.mIdentifiers.insert(std::make_pair(std::string(k), id));
        }

        langDef.mTokenize = [](const char * in_begin, const char * in_end,
            const char *& out_begin, const char *& out_end,
            TextEditor::PaletteIndex & paletteIndex) -> bool
        {
            paletteIndex = TextEditor::PaletteIndex::Max;

            while (in_begin < in_end && isascii(*in_begin) && isblank(*in_begin))
                in_begin++;

            if (in_begin == in_end)
            {
                out_begin = in_end;
                out_end = in_end;
                paletteIndex = TextEditor::PaletteIndex::Default;
            }
            else if (*in_begin == '#')
            {
                out_begin = in_begin;
                in_begin++;
                while (in_begin < in_end && *in_begin != '\n')
                    in_begin++;

                out_end = in_begin;
                paletteIndex = TextEditor::PaletteIndex::Comment;
            }
            else if (TokenizeCStyleString(in_begin, in_end, out_begin, out_end))
                paletteIndex = TextEditor::PaletteIndex::String;
            else if (TokenizeCStyleCharacterLiteral(in_begin, in_end, out_begin, out_end))
                paletteIndex = TextEditor::PaletteIndex::CharLiteral;
            else if (TokenizeCStyleIdentifier(in_begin, in_end, out_begin, out_end))
                paletteIndex = TextEditor::PaletteIndex::Identifier;
            else if (TokenizeCStyleNumber(in_begin, in_end, out_begin, out_end))
                paletteIndex = TextEditor::PaletteIndex::Number;
            else if (TokenizeCStylePunctuation(in_begin, in_end, out_begin, out_end))
                paletteIndex = TextEditor::PaletteIndex::Punctuation;

            return paletteIndex != TextEditor::PaletteIndex::Max;
        };

        langDef.mCommentStart = "";
        langDef.mCommentEnd = "";
        langDef.mSingleLineComment = "#";

        langDef.mCaseSensitive = true;
        langDef.mAutoIndentation = true;

        langDef.mName = "Python";

        inited = true;
    }

    return langDef;
}


void GuiTextEditor::updateLanguageDefinition() {
    switch(m_fileType)
    {
        case FileType::CPP:
            editor.SetLanguageDefinition(
                TextEditor::LanguageDefinition::CPlusPlus());
            break;

        case FileType::XML:
            editor.SetLanguageDefinition(
                languageDefinition_XML());
            break;

        case FileType::Scene:
            editor.SetLanguageDefinition(scene_syntax::assist_ts());
            break;

        case FileType::Python:
            editor.SetLanguageDefinition(
                languageDefinition_Python());
            break;

        case FileType::Auto:
        {
            auto ext = std::filesystem::path(
                d_filename.getValue()).extension().string();

            if(ext == ".ts") {
                editor.SetLanguageDefinition(scene_syntax::assist_ts());
                m_fileType = FileType::Scene;
            }

            else if(ext == ".xml" || ext == ".scn" || ext == ".flow") {
                editor.SetLanguageDefinition(languageDefinition_XML());
                m_fileType = FileType::XML;
            }

            else if(ext == ".py") {
                editor.SetLanguageDefinition(languageDefinition_Python());
                m_fileType = FileType::Python;
            }

            else if(ext == ".h" || ext == ".hpp" || ext == ".c" || ext == ".cpp" || ext == ".inl") {
                editor.SetLanguageDefinition(TextEditor::LanguageDefinition::CPlusPlus());
                m_fileType = FileType::CPP;
            }

            else
                editor.SetLanguageDefinition(
                    TextEditor::LanguageDefinition::CPlusPlus());

            break;
        }
    }
}

TextEditor::Coordinates GuiTextEditor::GetSelectionStart() const { return hack_GetSelectionStart(editor); }

TextEditor::Coordinates GuiTextEditor::GetSelectionEnd() const { return hack_GetSelectionEnd(editor); }

int GuiTextEditorInt = CustomGUIFactory::RegisterClass()
.add<GuiTextEditor>("GuiTextEditor");

}
