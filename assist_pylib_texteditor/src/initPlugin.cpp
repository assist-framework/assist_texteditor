#include <chrono>
#include <mutex>
#include <filesystem>
#include <assist/core/helper/Scheduler.h>
#include <assist/core/helper/PluginRepository.h>
#include <assist/pylib/AssistPython.h>
#include <assist/visual/imgui.h>

namespace assist::pylib::texteditor {

static PyModuleDef * getModule() {
    static PyMethodDef module_commands[] = {
        {NULL, NULL, 0, NULL}        /* Sentinel */
    };

    static struct PyModuleDef libassist_pylib_texteditor_Module = {
        PyModuleDef_HEAD_INIT,
        "pylib_texteditor",   /* name of module */
        NULL, /* module documentation, may be NULL */
        -1,       /* size of per-interpreter state of the module,
                     or -1 if the module keeps state in global variables. */
        module_commands,
        NULL,
        NULL,
        NULL,
        NULL
    };

    return &libassist_pylib_texteditor_Module;
}

PyMODINIT_FUNC PyInit_libassist_pylib_texteditor(void) {
    static PyObject* m_assistObject = NULL;
    if (m_assistObject == NULL) m_assistObject = PyModule_Create(getModule());
    return m_assistObject;
}

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {

}

}
