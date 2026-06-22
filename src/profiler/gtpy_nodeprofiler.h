/* GTlab - Gas Turbine laboratory
 * Source File: gtpy_nodeprofiler.h
 *
 * SPDX-License-Identifier: Apache-2.0
 * SPDX-FileCopyrightText: 2026 German Aerospace Center (DLR)
 */

#ifndef GTPY_NODEPROFILER_H
#define GTPY_NODEPROFILER_H

#include "PythonQtPythonInclude.h"

#include <QString>

namespace gt
{
namespace nodes
{
namespace python
{

/**
 * @brief The NodeProfilerScope class
 *
 * RAII helper that installs a native (C-level) Python profile callback via
 * PyEval_SetProfile() on the *current* thread for the duration of its
 * lifetime and removes it again on destruction.
 *
 * Background / Python 3.9 constraints:
 *  - Python profile and trace hooks are stored per thread state and are only
 *    invoked for frames that are *entered after* the hook is installed.
 *    Therefore the scope must be created on the very thread that evaluates the
 *    node script, right before the script runs.
 *  - The low-overhead, multi-version way to register a callback is the C API
 *    PyEval_SetProfile(). The newer sys.monitoring API (PEP 669) is only
 *    available from Python 3.12 onwards and is intentionally not used here so
 *    the code keeps working on Python 3.9.
 *  - PyEval_SetProfile() must be called while holding the GIL. The caller is
 *    responsible for holding the GIL for the whole lifetime of this object
 *    (e.g. via GTPY_GIL_SCOPE).
 *
 * The callback captures every Python call/return as well as every C
 * function call/return that happens on the thread while the scope is alive,
 * which covers the complete execution of a Python node (input
 * deserialization, the user script and output serialization).
 */
class NodeProfilerScope
{
public:
    /**
     * @brief Installs the profile callback on the current thread.
     * @param nodeName Optional label (e.g. the node's object name) used to
     * tag the captured events so output of concurrently evaluated nodes can be
     * told apart.
     *
     * The GIL must be held when constructing this object.
     */
    explicit NodeProfilerScope(QString nodeName = {});

    /**
     * @brief Removes the profile callback from the current thread.
     *
     * The GIL must be held when destroying this object.
     */
    ~NodeProfilerScope();

    NodeProfilerScope(const NodeProfilerScope&) = delete;
    NodeProfilerScope& operator=(const NodeProfilerScope&) = delete;
    NodeProfilerScope(NodeProfilerScope&&) = delete;
    NodeProfilerScope& operator=(NodeProfilerScope&&) = delete;

private:
    /// Whether the callback was installed and still needs to be removed.
    bool m_installed{false};
};

} // namespace python
} // namespace nodes
} // namespace gt

#endif // GTPY_NODEPROFILER_H
