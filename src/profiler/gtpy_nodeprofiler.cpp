/* GTlab - Gas Turbine laboratory
 * Source File: gtpy_nodeprofiler.cpp
 *
 * SPDX-License-Identifier: Apache-2.0
 * SPDX-FileCopyrightText: 2026 German Aerospace Center (DLR)
 */

#include "gtpy_nodeprofiler.h"

// Needed for PyFrame_GetCode()/PyFrame_GetLineNumber() and the PyCodeObject
// fields. PyFrame_GetCode() exists since Python 3.9, which matches the
// minimum version this hook targets.
#include <frameobject.h>

#include "gt_logging.h"

#include <utility>

namespace
{

/// Per-thread label of the node currently being profiled. Python profile
/// hooks are per thread state, so thread-local storage keeps the bookkeeping
/// of concurrently evaluated nodes independent without having to allocate a
/// Python object to carry the state through PyEval_SetProfile().
thread_local QString s_activeNodeName{};

/// Maps a PyTrace_* event code to a short, human readable name.
const char*
eventName(int what)
{
    switch (what)
    {
        case PyTrace_CALL:        return "call";
        case PyTrace_RETURN:      return "return";
        case PyTrace_C_CALL:      return "c_call";
        case PyTrace_C_RETURN:    return "c_return";
        case PyTrace_C_EXCEPTION: return "c_exception";
        case PyTrace_EXCEPTION:   return "exception";
        case PyTrace_LINE:        return "line";
        default:                  return "unknown";
    }
}

/// Builds the common "[PyProfile <node>]" log prefix.
QString
logPrefix()
{
    QString prefix = QStringLiteral("[PyProfile");

    if (!s_activeNodeName.isEmpty())
    {
        prefix += QStringLiteral(" ") + s_activeNodeName;
    }

    return prefix + QStringLiteral("]");
}

/**
 * @brief Native profile callback compatible with PyEval_SetProfile() on
 * Python 3.9+.
 *
 * It is invoked with the GIL held for every Python call/return and every C
 * function call/return that happens on the thread it was installed on.
 *
 * The interpreter temporarily disables tracing while this function runs, so it
 * is not re-entered by the calls it makes itself. Returning 0 signals success;
 * returning -1 would abort execution and propagate an error, therefore this
 * hook is careful never to leave a Python error indicator set.
 *
 * This is the single place to customise what should happen for each captured
 * event. The default implementation forwards the events to the GTlab trace
 * log.
 */
int
gtpyProfileCallback(PyObject* /*obj*/, PyFrameObject* frame, int what,
                    PyObject* arg)
{
    // Preserve any pending exception (e.g. while an error is propagating on a
    // RETURN/C_EXCEPTION event) so observing the event cannot disturb the
    // interpreter state of the running script.
    PyObject* errType = nullptr;
    PyObject* errValue = nullptr;
    PyObject* errTb = nullptr;
    PyErr_Fetch(&errType, &errValue, &errTb);

    switch (what)
    {
        case PyTrace_CALL:
        case PyTrace_RETURN:
        {
            // Python-level call/return: read the location from the frame's
            // code object. PyFrame_GetCode() returns a new reference.
            if (PyCodeObject* code = PyFrame_GetCode(frame))
            {
                const char* func = PyUnicode_AsUTF8(code->co_name);
                const char* file = PyUnicode_AsUTF8(code->co_filename);
                int line = PyFrame_GetLineNumber(frame);

                gtTrace() << logPrefix() + QStringLiteral(" ") +
                                 QString::fromUtf8(eventName(what)) +
                                 QStringLiteral(" ") +
                                 QString::fromUtf8(func ? func : "?") +
                                 QStringLiteral(" (") +
                                 QString::fromUtf8(file ? file : "?") +
                                 QStringLiteral(":") + QString::number(line) +
                                 QStringLiteral(")");

                Py_DECREF(code);
            }
            break;
        }
        case PyTrace_C_CALL:
        case PyTrace_C_RETURN:
        case PyTrace_C_EXCEPTION:
        {
            // C-level call/return: 'arg' is the C function being called.
            PyObject* repr = arg ? PyObject_Repr(arg) : nullptr;
            const char* name = repr ? PyUnicode_AsUTF8(repr) : nullptr;

            gtTrace() << logPrefix() + QStringLiteral(" ") +
                             QString::fromUtf8(eventName(what)) +
                             QStringLiteral(" ") +
                             QString::fromUtf8(name ? name : "?");

            Py_XDECREF(repr);
            break;
        }
        default:
            break;
    }

    // Restore the saved exception state. This also clears any error that the
    // logging logic above might have set (e.g. a failed PyObject_Repr()).
    PyErr_Restore(errType, errValue, errTb);

    return 0;
}

} // namespace

gt::nodes::python::NodeProfilerScope::NodeProfilerScope(QString nodeName)
{
    // Must be called with the GIL held. Installs the profile hook on the
    // current thread only; it stays active until this object is destroyed.
    s_activeNodeName = std::move(nodeName);
    PyEval_SetProfile(gtpyProfileCallback, nullptr);
    m_installed = true;
}

gt::nodes::python::NodeProfilerScope::~NodeProfilerScope()
{
    if (!m_installed) return;

    // Remove the profile hook from the current thread. Must be called with the
    // GIL held (guaranteed by the caller's surrounding GIL scope).
    PyEval_SetProfile(nullptr, nullptr);
    s_activeNodeName.clear();
}
