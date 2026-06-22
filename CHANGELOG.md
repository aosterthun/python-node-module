# Changelog
All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]
### Added
 - Added support for python modules compiled with python versions other than 3.9
 - Added a native (C-level) Python profiler hook that captures every call/return
   happening inside a Python node during evaluation, using `PyEval_SetProfile`
   (compatible with Python 3.9)

## [0.5.0] - 2025-07-13
### Added
 - Added the node name prefix to `print()` messages, to improve
   better traceability of logging messages

## [0.4.0] - 2025-02-12
### Added
 - Added example
 - Added more documentation

### Fixed
 - Fixed propagation of errors, in case of an error in the node script

## [0.3.0] - 2024-09-25
### Fixed
- Adaptions needed for compatibility to intelligraph 0-12

### Added
- Option to show matplotlib plot on node - #7

## [0.2.0] - 2024-08-15
### Fixed
- Adaptions needed for compatibility to intelligraph 0-11

## [0.1.1] - 2024-07-11
### Changed
- Improve editor #3

## [0.1.0] - 2024-04-22
### Added
 - Initial Release
