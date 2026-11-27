#pragma once

#include <assist/core/type/Vec.h>
#include <assist/visual/custom_gui/BaseCustomGUI.h>
#include <assist/visual/custom_gui/MainMenuBar.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/core/model/Context.h>
#include <assist/pylib/AssistPython.h>
#ifdef _WIN32
#  include <io.h>
#else
#  include <unistd.h>
#endif
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <imfilebrowser.h>
#include <TextEditor.h>
#include <assist/visual/Utils.h>

namespace assist::pylib {

class BasePythonTerminal {
public:

    enum class FocusTarget {
        None,
        Input,
        Editor
    };

    BasePythonTerminal() {
        m_id = 0;
        m_ask_focus = false;
        m_ask_scroll = false;
        m_ask_endline = false;

        m_text_changed = false;

        load_script();
    }

    virtual ~BasePythonTerminal() {}

    void load_script() {
        std::string script_file = core::helper::FileRepository::getScenePath() + ".py";
        std::ifstream t(script_file);
        if (! t.is_open()) return;

        std::stringstream buffer;
        buffer << t.rdbuf();
        editor.SetText(buffer.str().c_str());
        m_text_changed = false;
    }

    void draw_terminal(float & bottom_height,float & right_width) {
        float width = ImGui::GetContentRegionAvail().x - right_width - 15;
        float height = ImGui::GetContentRegionAvail().y - bottom_height - 10;

        visual::Splitter("##PythonSplitterTerminal", false, 4.0f, &height, &bottom_height, 200.0f, 20.0f);

        ImGui::BeginChild("PythonLog", ImVec2(0, height),false);
            visual::Splitter("##PythonSplitterScript", true, 4.0f, &width, &right_width, 200.0f, 10.0f);

            ImGui::BeginChild("PythonLogConsol", ImVec2(width,height),false,ImGuiWindowFlags_HorizontalScrollbar);
                showTerminal();
            ImGui::EndChild();
            ImGui::SameLine();
            ImGui::BeginChild("PythonLogScript", ImVec2(right_width,0),false);

                ImGui::BeginTabBar("AdditionalView",ImGuiTabBarFlags_Reorderable);
                if (ImGui::BeginTabItem("script")) {
                    showScriptFile();
                    ImGui::EndTabItem();
                }

                if (ImGui::BeginTabItem("variables")) {
                    showVariablesFile();
                    ImGui::EndTabItem();
                }


                ImGui::EndTabBar();


            ImGui::EndChild();
        ImGui::EndChild();

        ImGui::BeginChild("PythonCommand", ImVec2(0, bottom_height),false);
            showPrompt();
        ImGui::EndChild();

        if (ImGui::IsKeyPressed(ImGuiKey_F1)) {
            execute_script();
        }

        if (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Space)) {
            if (m_focus == FocusTarget::Input) {
                m_completion_items = doCompletion(m_input_buffer,m_cursorPos);
            } else if (m_focus == FocusTarget::Editor) {
                m_completion_items = doCompletion(editor.GetText(),getCursorIndex());
            }

            if(!m_completion_items.empty()) {
                ImGui::SetNextWindowPos(m_completion_pos);
                ImGui::SetNextWindowSize(ImVec2(300, 200));
                ImGui::OpenPopup("completion");

                m_completion_index = 0;
            }
        }


        if (ImGui::BeginPopup("completion")) {
            for (int i = 0; i < (int)m_completion_items.size(); i++) {
                const auto& item = m_completion_items[i];

                bool selected = (i == m_completion_index);

                if (selected)
                    ImGui::PushStyleColor(ImGuiCol_Header, IM_COL32(100,100,255,255));

                if (ImGui::Selectable(item.first.c_str(), selected)) {
                    applyCompletion(item.first);
                    ImGui::CloseCurrentPopup();
                }

                if (selected)
                    ImGui::PopStyleColor();
            }

            if (ImGui::IsKeyPressed(ImGuiKey_DownArrow)) {
                m_completion_index = (m_completion_index + 1) % m_completion_items.size();
            }
            if (ImGui::IsKeyPressed(ImGuiKey_UpArrow)) {
                m_completion_index = (m_completion_index - 1 + m_completion_items.size()) % m_completion_items.size();
            }

            if (ImGui::IsKeyPressed(ImGuiKey_Enter) || ImGui::IsKeyPressed(ImGuiKey_Tab)) {
                applyCompletion(m_completion_items[m_completion_index].first);
                ImGui::CloseCurrentPopup();
            }

            if (ImGui::IsKeyPressed(ImGuiKey_Escape)) {
                ImGui::CloseCurrentPopup();
            }

            ImGui::EndPopup();
        }
    }

    void showTerminal() {
        ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(0,255,0,255));
        ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(0,0,0,255));

        ImGuiInputTextFlags input_text_flags = ImGuiInputTextFlags_ReadOnly | ImGuiInputTextFlags_NoHorizontalScroll;

        auto sz = ImGui::CalcTextSize(m_terminal.str().c_str());
        double x_size = std::max(sz.x+20,ImGui::GetContentRegionAvail().x);

        ImGui::InputTextMultiline("##TerminalLog", (char*) m_terminal.str().c_str(),
                                  m_terminal.str().size(), ImVec2(x_size,sz.y+20), input_text_flags);
        // if (m_ask_scroll) {
        //     ImGui::SetKeyboardFocusHere(-1); // Auto focus previous widget
        // }

        ImGui::PopStyleColor();
        ImGui::PopStyleColor();


        if (m_ask_scroll) {
            ImGui::SetScrollHereY(1.0f);
            m_ask_scroll = false;
        }
    }

    void showVariablesFile() {
        PyObject *pName = PyUnicode_FromString("__main__");
        if (pName == NULL) return ;

        PyObject *pModule = PyImport_Import(pName);
        Py_XDECREF(pName);


        // PyObject *main = PyImport_AddModule("__main__");
        // if (!main) return;

        PyObject *globals_dict = PyModule_GetDict(pModule);

        // Récupérer les clés (noms des variables)
        PyObject* keys = PyDict_Keys(globals_dict);
        if (!keys) {
            std::cerr << "Erreur : Impossible d'obtenir les clés du dictionnaire global.\n";
            return;
        }

        // Parcourir toutes les variables
        Py_ssize_t size = PyList_Size(keys);
        for (Py_ssize_t i = 0; i < size; i++) {
            PyObject* key = PyList_GetItem(keys, i);  // Récupérer le nom de la variable
            PyObject* value = PyDict_GetItem(globals_dict, key);  // Récupérer la valeur associée

            if (PyUnicode_Check(key)) {  // Vérifier si c'est une chaîne de caractères
                std::string var_name = PyUnicode_AsUTF8(key);

                // Récupérer le type de la variable
                PyObject* type_obj = PyObject_Type(value);
                std::string type_name = "<unknown>";
                if (type_obj) {
                    PyObject* type_str = PyObject_GetAttrString(type_obj, "__name__");  // Obtenir le nom du type
                    if (type_str && PyUnicode_Check(type_str)) {
                        type_name = PyUnicode_AsUTF8(type_str);
                    }
                    Py_DECREF(type_str);
                    Py_DECREF(type_obj);
                }

                // Convertir la valeur en string pour affichage
                std::string var_value = value ? PyUnicode_AsUTF8(PyObject_Repr(value)) : "<null>";

                std::string text = var_name + " (" + type_name + ") = " + var_value;
                if (ImGui::Selectable(text.c_str())) {
                    m_input_buffer = var_name;
                    m_ask_focus = true;
                    m_ask_endline = true;
                }
            }
        }

        Py_DECREF(keys);
    }

    void showScriptFile() {
        std::string script_file = core::helper::FileRepository::getScenePath() + ".py";
        ImGui::Text("%s",script_file.c_str());

        editor.Render("TextEditor",ImVec2(ImGui::GetContentRegionAvail().x,ImGui::GetContentRegionAvail().y-30));
        if (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Space) && m_focus == FocusTarget::Editor) {
            computeEditorCursorPos();
        }

        if (ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows))
            m_focus = FocusTarget::Editor;

        if (editor.IsTextChanged()) {
            m_text_changed = true;
        }

        ImGui::Separator();
        if (ImGui::Button("Run Script")) {
            execute_script();
            m_ask_scroll = true;
        }

        ImGui::SameLine();
        if (ImGui::Button("Clear")) {
            m_terminal.str(std::string());
        }

        if (m_text_changed) {
            ImGui::SameLine();
            if (ImGui::Button("Save")) {
                doSave(script_file);
            }
        }
    }

    void computeEditorCursorPos() {
        auto cursor = editor.GetCursorPosition();

        ImVec2 origin = ImGui::GetItemRectMin();
        float lineH = ImGui::GetTextLineHeight();

        // base position (ligne)
        float y = origin.y + cursor.mLine * lineH + lineH;

        // récupère la ligne actuelle
        std::string line = editor.GetCurrentLineText();

        // texte avant curseur
        int col = std::min<int>(cursor.mColumn, (int)line.size());
        std::string before = line.substr(0, col);

        // IMPORTANT: calcule largeur réelle (monospace approx OK)
        float x = origin.x + ImGui::CalcTextSize(before.c_str()).x;

        m_completion_pos = ImVec2(x, y);
    }

    void applyCompletion(const std::string& item) {
        if (m_focus == FocusTarget::Editor) {
            applyCompletionEditor(item);
        } else if (m_focus == FocusTarget::Input) {
            applyCompletionInput(item);
        }
    }

    void applyCompletionInput(const std::string& item)
    {
        // sécurité
        if (m_cursorPos < 0 || m_cursorPos > (int)m_input_buffer.size())
            m_cursorPos = (int)m_input_buffer.size();

        // buffer local modifiable (IMPORTANT: on travaille sur m_input_buffer)
        std::string& buf = m_input_buffer;

        int col = m_cursorPos;

        // remonter jusqu'au début du "mot"
        auto isWordChar = [](char c) {
            return std::isalnum((unsigned char)c) || c == '_';
        };

        int start = col;
        while (start > 0 && isWordChar(buf[start - 1])) {
            start--;
        }

        int end = col;

        // 1) supprimer l'ancien mot
        buf.erase(start, end - start);

        // 2) insérer la complétion
        buf.insert(start, item);

        // 3) repositionner curseur à la fin du mot inséré
        m_cursorPos = start + (int)item.size();

        // 4) forcer ImGui à sync le curseur (IMPORTANT)
        m_ask_endline = true;
        m_ask_focus = true;
    }

    void applyCompletionEditor(const std::string& item) {
        auto cursor = editor.GetCursorPosition();
        auto line = editor.GetCurrentLineText();

        int col = cursor.mColumn;

        int start = col;
        while (start > 0 &&
              (isalnum(line[start - 1]) || line[start - 1] == '_')) {
            start--;
        }

        TextEditor::Coordinates startPos(cursor.mLine, start);
        TextEditor::Coordinates endPos(cursor.mLine, col);

        editor.SetCursorPosition(startPos);   // IMPORTANT
        editor.SetSelection(startPos, endPos);

        editor.Delete(); // <- clé du fix (force l’effacement)

        editor.InsertText(item);
    }



    void doSave(const std::string & path) {
        std::ofstream file(path.c_str());
        if (file.is_open()) {
            file << editor.GetText();
            file.close();
            m_text_changed = false;
            return;
        }

        std::cerr << "Cannot write in file " << path.c_str() << std::endl;
    }

    std::string getCurrentWord()
    {
        auto cursor = editor.GetCursorPosition();
        auto line = editor.GetCurrentLineText();

        if (line.empty())
            return "";

        int col = std::min<int>(cursor.mColumn, (int)line.size());
        if (col <= 0) return "";

        int start = col;

        auto isExprChar = [](char c) {
            return std::isalnum((unsigned char)c) ||
                   c == '_' || c == '.';
        };

        while (start > 0 && isExprChar(line[start - 1]))
            start--;

        return line.substr(start, col - start);
    }

    std::vector<std::string> getPythonCompletions(const std::string& prefix) {
        std::vector<std::string> results;

        PyObject *main = PyImport_AddModule("__main__");
        PyObject *dict = PyModule_GetDict(main);

        PyObject *keys = PyDict_Keys(dict);
        Py_ssize_t size = PyList_Size(keys);

        for (Py_ssize_t i = 0; i < size; i++) {
            PyObject* key = PyList_GetItem(keys, i);

            if (PyUnicode_Check(key)) {
                std::string name = PyUnicode_AsUTF8(key);
                if (name.rfind(prefix, 0) == 0) {
                    results.push_back(name);
                }
            }
        }

        Py_DECREF(keys);
        return results;
    }

    void computeInputCursorPos() {
        if (m_focus == FocusTarget::Input) {
            ImVec2 input_pos = ImGui::GetItemRectMin();
            ImVec2 cursor_screen = input_pos;

            std::string before_cursor = m_input_buffer.substr(0, m_cursorPos);

            // découpe lignes (multiline)
            size_t last_newline = before_cursor.find_last_of('\n');

            std::string current_line = (last_newline == std::string::npos)
                ? before_cursor
                : before_cursor.substr(last_newline + 1);

            // offset X = largeur de la ligne courante
            cursor_screen.x += ImGui::CalcTextSize(current_line.c_str()).x;

            // offset Y = nombre de lignes * hauteur ligne
            int line_count = std::count(before_cursor.begin(), before_cursor.end(), '\n');

            cursor_screen.y += line_count * ImGui::GetTextLineHeight();

            // petite marge
            cursor_screen.y += ImGui::GetTextLineHeight();

            m_completion_pos = cursor_screen;
        }
    }

    int getCursorIndex() {
        auto cursor = editor.GetCursorPosition();
        std::string text = editor.GetText();

        int line = 0;
        int col  = 0;
        int index = 0;

        for (int i = 0; i < (int)text.size(); ++i)
        {
            if (line == cursor.mLine && col == cursor.mColumn)
                return index;

            if (text[i] == '\n')
            {
                line++;
                col = 0;
            }
            else
            {
                col++;
            }

            index++;
        }

        return index;
    }

    void showPrompt() {
        ImVec2 size(ImGui::GetContentRegionAvail().x,ImGui::GetContentRegionAvail().y);



        auto input_callback = [](ImGuiInputTextCallbackData * data) -> int {
            BasePythonTerminal* terminal = (BasePythonTerminal*)data->UserData;

            if (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_UpArrow)) {
                terminal->doHistoryUp();
                std::string& str = terminal->m_input_buffer;
                data->DeleteChars(0, data->BufTextLen);
                data->InsertChars(0, str.c_str());
            } else if (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_DownArrow)) {
                terminal->doHistoryDown();
                std::string& str = terminal->m_input_buffer;
                data->DeleteChars(0, data->BufTextLen);
                data->InsertChars(0, str.c_str());
            }
            if (terminal->m_ask_endline) {
                data->CursorPos = data->BufTextLen;
                terminal->m_ask_endline=false;
            }

            terminal->m_cursorPos = data->CursorPos;

            return 0;
        };

        ImGuiInputTextFlags input_text_flags = ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_CtrlEnterForNewLine | ImGuiInputTextFlags_NoHorizontalScroll | ImGuiInputTextFlags_AllowTabInput | ImGuiInputTextFlags_CallbackAlways | ImGuiInputTextFlags_AutoSelectAll;
        if (ImGui::InputTextMultiline("##PythonPrompt", &m_input_buffer, size, input_text_flags, input_callback ,this)) {
            execute_command();
            m_ask_focus = true;
            m_ask_scroll = true;
        }

        if (ImGui::IsItemActive())
            m_focus = FocusTarget::Input;

        if (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Space) && m_focus == FocusTarget::Input) {
            computeInputCursorPos();
        }

        if (!m_ask_scroll && m_ask_focus) {
            ImGuiID id = ImGui::GetID("##PythonPrompt");
            if (ImGui::GetActiveID() == id) m_ask_focus = false;
            ImGui::ActivateItemByID(id);
        }
    }

    void execute_with_output(const std::string& command) {
#ifdef _WIN32
        constexpr auto duplicate = _dup;
        constexpr auto redirect = _dup2;
        constexpr auto closeDescriptor = _close;
        constexpr auto fileDescriptor = _fileno;
#else
        constexpr auto duplicate = dup;
        constexpr auto redirect = dup2;
        constexpr auto closeDescriptor = close;
        constexpr auto fileDescriptor = fileno;
#endif
        std::error_code pathError;
        const auto temporaryDirectory = std::filesystem::temp_directory_path(pathError);
        if (pathError) {
            pylib::AssistPython::executeCommand(command);
            return;
        }

        const auto path = temporaryDirectory / "assist_log";
#ifdef _WIN32
        std::FILE* capture = _wfopen(path.c_str(), L"w+");
#else
        std::FILE* capture = std::fopen(path.c_str(), "w+");
#endif
        if (!capture) {
            pylib::AssistPython::executeCommand(command);
            return;
        }

        std::fflush(stdout);
        std::fflush(stderr);
        const int stdoutDescriptor = fileDescriptor(stdout);
        const int stderrDescriptor = fileDescriptor(stderr);
        const int savedStdout = duplicate(stdoutDescriptor);
        const int savedStderr = duplicate(stderrDescriptor);
        if (savedStdout >= 0 && savedStderr >= 0) {
            const int captureDescriptor = fileDescriptor(capture);
            redirect(captureDescriptor, stdoutDescriptor);
            redirect(captureDescriptor, stderrDescriptor);
        }

        pylib::AssistPython::executeCommand(command);
        std::fflush(stdout);
        std::fflush(stderr);

        if (savedStdout >= 0) {
            redirect(savedStdout, stdoutDescriptor);
            closeDescriptor(savedStdout);
        }
        if (savedStderr >= 0) {
            redirect(savedStderr, stderrDescriptor);
            closeDescriptor(savedStderr);
        }

        std::rewind(capture);
        char buffer[4096];
        char last = '\n';
        while (const auto count = std::fread(buffer, 1, sizeof(buffer), capture)) {
            m_terminal.write(buffer, count);
            last = buffer[count - 1];
        }
        if (last != '\n')
            m_terminal << '\n';
        std::fclose(capture);
    }

    void execute_script() {
        m_terminal << "$ SCRIPT EXECUTED" << std::endl;

        execute_with_output(editor.GetText());

        m_history.push_back(m_input_buffer);
        m_id=m_history.size();
        m_ask_scroll = true;

        fflush(stdout);
        fflush(stderr);
    }

    void execute_command() {
        if (m_input_buffer.empty()) return;

        m_terminal << "$ " <<  m_input_buffer << std::endl;

        execute_with_output(m_input_buffer);

        m_history.push_back(m_input_buffer);
        m_id=m_history.size();
        m_ask_scroll = true;
        m_ask_focus = true;

        fflush(stdout);
        fflush(stderr);

        m_input_buffer.clear();
    }

    void doHistoryUp() {
        if (m_id) m_id--;
        if (m_id<m_history.size()) {
            m_input_buffer = m_history[m_id];
        }
        m_ask_focus = true;
        m_ask_endline = true;
    }

    void doHistoryDown() {
        if (m_history.empty() || m_id>=m_history.size()-1) {
            m_id = m_history.size();
            m_input_buffer.clear();
        } else {
            m_id++;
            m_input_buffer = m_history[m_id];
        }
        m_ask_focus = true;
        m_ask_endline = true;
    }

    std::string extractPythonExprSmart(const std::string& text, int cursor)
    {
        int i = cursor;

        auto isExprChar = [](char c)
        {
            return std::isalnum((unsigned char)c)
                || c == '_'
                || c == '.'
                || c == '('
                || c == ')'
                || c == '"'
                || c == '\''
                || c == '['
                || c == ']';
        };

        // 1. remonter jusqu'à espace OU '=' OU début de ligne
        while (i > 0)
        {
            char c = text[i - 1];

            if (c == '=' || c == '\n')
                break;

            if (!isExprChar(c))
                break;

            i--;
        }

        return text.substr(i, cursor - i);
    }

    std::string stripLeftSideOfAssignment(const std::string& expr)
    {
        size_t eq = expr.rfind('=');

        if (eq == std::string::npos)
            return expr;

        return expr.substr(eq + 1);
    }

    std::vector<std::pair<std::string,bool>> doCompletion(std::string prompt, unsigned cursor) {
        std::vector<std::pair<std::string,bool>> candidates;

        std::string exprRaw = extractPythonExprSmart(prompt, cursor);
        std::string expr = stripLeftSideOfAssignment(exprRaw);

        size_t dot = expr.rfind('.');
        if (dot == std::string::npos)
            return {};

        std::string command = expr.substr(0, dot);
        std::string subcmd  = expr.substr(dot + 1);

        PyObject *pName = PyUnicode_FromString("__main__");
        if (pName == NULL) {
            std::cerr << "No module __main__" << std::endl;
            return candidates;
        }

        PyObject *pModule = PyImport_Import(pName);
        Py_XDECREF(pName);

        if (pModule == NULL) {
            std::cerr << "No module __main__" << std::endl;
            return candidates;
        }

        PyObject * pDict = PyModule_GetDict(pModule);
        if (pDict == NULL) {
            std::cerr << "No dictionary " << std::endl;
            return candidates;
        }

        PyObject *res = PyRun_String(command.c_str(), Py_eval_input, pDict, pDict);

//        std::vector<std::string> candidates;
//        std::vector<bool> isfonction;
        if (res) {
            PyObject *resDict = PyObject_GenericGetDict(res, NULL);

            if (PyDict_Size(resDict) > 0) {
                PyObject *pKey = nullptr, *pValue = nullptr;
                for (Py_ssize_t i = 0; PyDict_Next(resDict, &i, &pKey, &pValue);) {
                    std::string fct_name(PyUnicode_AsUTF8(pKey));
                    if (fct_name.substr(0, subcmd.size()) == subcmd) {
                        candidates.push_back({fct_name,PyCallable_Check(pValue)});
                    }
                }
            } else {
                PyObject *pKey = nullptr, *pValue = nullptr;
                for (Py_ssize_t i = 0; PyDict_Next(Py_TYPE(res)->tp_dict, &i, &pKey, &pValue);) {
                    std::string fct_name(PyUnicode_AsUTF8(pKey));
                    if (fct_name.substr(0, subcmd.size()) == subcmd) {
                        candidates.push_back({fct_name,PyCallable_Check(pValue)});
                    }
                }
            }
        }

        return candidates;
    }


private:
    std::string m_input_buffer;

    std::stringstream m_terminal;
    std::vector<std::string> m_history;
    unsigned m_id;
    bool m_ask_focus;
    bool m_ask_scroll;
    bool m_ask_endline;
    bool m_text_changed;
    int m_cursorPos;

    TextEditor editor;

    std::vector<std::pair<std::string,bool> > m_completion_items;
    int m_completion_index = 0;
    ImVec2 m_completion_pos;

    FocusTarget m_focus = FocusTarget::None;
};


class PythonTerminal : public visual::BaseCustomGUI, public BasePythonTerminal {
public:

    Params<float> m_bottom_height;
    Params<float> m_right_width;

    PythonTerminal()
    : m_bottom_height(_init((float) 100,"bottom_height","width of the terminal"))
    , m_right_width(_init((float) 400,"right_width","height of the input"))
    {}

    void draw(visual::MainWindow *) override {
        float bottom_height = m_bottom_height.getValue();
        float right_width = m_right_width.getValue();

        draw_terminal(bottom_height,right_width);

        if (bottom_height != m_bottom_height.getValue()) m_bottom_height.setValue(bottom_height);
        if (right_width != m_right_width.getValue()) m_right_width.setValue(right_width);
    }
};

class MenuPythonTerminal : public visual::MenuBarItem, public BasePythonTerminal {
public:

    MenuPythonTerminal()
    : visual::MenuBarItem("Python")
    , m_show_terminal(false)
    , m_bottom_height(100)
    , m_right_width(400)
    {}

    void select() override {
        m_show_terminal = true;
        m_setSize = true;
    }

    void update() override {
        if (m_show_terminal) {
            ImGui::Begin("PythonTerminal",&m_show_terminal);

            ImGuiID id((long) this);

            if (m_setSize) ImGui::BeginChild(id,ImVec2(800,600));
            else ImGui::BeginChild(id);

            draw_terminal(m_bottom_height,m_right_width);

            ImGui::EndChild();

            ImGui::End();
        }
        m_setSize = false;
    }

private:
    bool m_setSize;
    bool m_show_terminal;
    float m_bottom_height;
    float m_right_width;
};

}
