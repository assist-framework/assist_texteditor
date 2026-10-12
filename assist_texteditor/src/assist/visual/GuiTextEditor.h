#pragma once
#include <memory>

#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <utility>

#include <assist/core/model/Base.h>
#include <assist/visual/custom_gui/BaseCustomGUI.h>
#include <assist/visual/widget/WidgetFactory.h>
#include <assist/core/helper/BackTrace.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/helper/Scheduler.h>
#include <TextEditor.h>
#include <assist/visual/AssistSceneSyntax.h>
#include <string>
#include <fstream>
#include <streambuf>

namespace assist::visual {


class GuiTextEditor: public BaseCustomGUI {
public:

    enum class FileType {
        Auto,
        CPP,
        XML,
        Python,
        Scene
    };

    Params<std::string> d_filename;

    GuiTextEditor()
    : d_filename(_init("filename","filename")) {
        d_filename.add_callback(std::bind(&GuiTextEditor::load_file,this));
    }

    void load_file() {
        std::ifstream t(d_filename.getValue());
        if (! t.is_open()) return;

        std::stringstream buffer;
        buffer << t.rdbuf();
        editor.SetText(buffer.str());
        t.close();

        updateLanguageDefinition();
    }

    void save_file() {
        std::ofstream t(d_filename.getValue());
        if (! t.is_open()) return;

        t<<editor.GetText();
        t.close();;
    }

    void draw(MainWindow *) override {
        auto diskHash = fileHash(d_filename.getValue());
        auto currentHash = computeHash(editor.GetText());

        bool disk_changed = diskHash != currentHash;

        ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_MenuBar;
        float height = ImGui::GetFrameHeight();
        if (ImGui::BeginViewportSideBar("##SecondaryMenuBar", NULL, ImGuiDir_Down, height, window_flags)) {
            if (ImGui::BeginMenuBar()) {
                std::string fn = d_filename.getValue().c_str();
                if (disk_changed) ImGui::TextColored(ImVec4(255,0,0,255),"%s",fn.c_str());
                else ImGui::TextColored(ImVec4(0,255,0,255),"%s",fn.c_str());

                if(disk_changed) {
                    ImGui::SameLine();
                    if(ImGui::Button("Save")) save_file();
                    ImGui::SameLine();
                    if(ImGui::Button("Reload")) load_file();
                }

                ImGui::SameLine();
                const char* types[] =
                {
                    "Auto",
                    "C++",
                    "XML",
                    "Python",
                    "Assist scene"
                };

                int current = static_cast<int>(m_fileType);

                ImGui::SetNextItemWidth(120);
                if(ImGui::Combo("##filetype", &current,
                                types, IM_ARRAYSIZE(types)))
                {
                    m_fileType = static_cast<FileType>(current);
                    updateLanguageDefinition();
                }

                ImGui::EndMenuBar();
            }
        }
        // ImGui::PopID();
        ImGui::End();

        editor.Render("TextEditor");
    }

    std::string computeHash(const std::string& text) {
        return std::to_string(std::hash<std::string>{}(text));
    }

    std::string fileHash(const std::string& filename) {
        std::ifstream f(filename);
        if(!f.is_open()) return {};

        std::stringstream buffer;
        buffer << f.rdbuf();
        TextEditor tmp_editor;
        tmp_editor.SetText(buffer.str());
        f.close();

        return computeHash(tmp_editor.GetText());
    }

    std::string lineCommentPrefix() const
    {
        switch(m_fileType)
        {
            case FileType::Python:
                return "#";

            case FileType::CPP:
                return "//";

        case FileType::XML:
            return "<!--";

            default:
                return "//";
        }
    }

    std::string lineCommentSuffix() const
    {
        switch(m_fileType)
        {
            case FileType::XML:
                return "-->";

            default:
                return "";
        }
    }

    void testKeys() override {
        if(testCtrl_plus_Key(ImGuiKey_S)) {
            save_file();
        } else if(testCtrl_plus_Key(ImGuiKey_D))
        {
            toggleCommentSelection();
        }
    }

    void updateLanguageDefinition();

    std::vector<std::string> splitLines(const std::string& text)
    {
        std::stringstream ss(text);

        std::vector<std::string> result;
        std::string line;

        while(std::getline(ss,line))
            result.push_back(line);

        return result;
    }

    std::string joinLines(
        const std::vector<std::string>& lines)
    {
        std::stringstream ss;

        for(size_t i=0;i<lines.size();++i)
        {
            ss << lines[i];

            if(i+1<lines.size())
                ss << '\n';
        }

        return ss.str();
    }

    TextEditor::Coordinates GetSelectionStart() const;

    TextEditor::Coordinates GetSelectionEnd() const;

    void toggleCommentSelection()
    {
        auto selStart = GetSelectionStart();
        auto selEnd   = GetSelectionEnd();

        auto lines = splitLines(editor.GetText());

        const std::string prefix = lineCommentPrefix();
        const std::string suffix = lineCommentSuffix();

        int firstLine, lastLine;

        // =========================
        // CAS 1 : ligne courante
        // =========================
        if (selStart.mLine == selEnd.mLine &&
            selStart.mColumn == selEnd.mColumn)
        {
            firstLine = lastLine = selStart.mLine;
        }
        else
        {
            firstLine = std::min(selStart.mLine, selEnd.mLine);
            lastLine  = std::max(selStart.mLine, selEnd.mLine);
        }

        // =========================
        // détecter commentaire complet
        // =========================
        bool allCommented = true;

        for (int line = firstLine; line <= lastLine; ++line)
        {
            if (line >= (int)lines.size())
                continue;

            std::string trimmed = lines[line];
            trimmed.erase(0, trimmed.find_first_not_of(" \t"));

            // CAS XML
            if (!suffix.empty())
            {
                if (!(trimmed.rfind(prefix, 0) == 0 &&
                      trimmed.size() >= prefix.size() + suffix.size() &&
                      trimmed.find(suffix) != std::string::npos))
                {
                    allCommented = false;
                    break;
                }
            }
            // CAS lignes (CPP / Python)
            else
            {
                if (trimmed.rfind(prefix, 0) != 0)
                {
                    allCommented = false;
                    break;
                }
            }
        }

        // =========================
        // toggle
        // =========================
        for (int line = firstLine; line <= lastLine; ++line)
        {
            if (line >= (int)lines.size())
                continue;

            // ================= XML =================
            if (!suffix.empty())
            {
                if (allCommented)
                {
                    // remove <!-- and -->
                    auto p1 = lines[line].find(prefix);
                    if (p1 != std::string::npos)
                        lines[line].erase(p1, prefix.size());

                    auto p2 = lines[line].find(suffix);
                    if (p2 != std::string::npos)
                        lines[line].erase(p2, suffix.size());
                }
                else
                {
                    // wrap line
                    lines[line] = prefix + lines[line] + suffix;
                }
            }
            // ================= CPP / Python =================
            else
            {
                if (allCommented)
                {
                    auto pos = lines[line].find(prefix);
                    if (pos != std::string::npos)
                        lines[line].erase(pos, prefix.size());
                }
                else
                {
                    auto pos = lines[line].find_first_not_of(" \t");
                    if (pos == std::string::npos)
                        pos = 0;

                    lines[line].insert(pos, prefix + " ");
                }
            }
        }

        editor.SetText(joinLines(lines));
    }
private:
    TextEditor editor;
    FileType m_fileType = FileType::Auto;

};

}
