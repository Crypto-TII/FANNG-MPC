#!/bin/bash
# Merged into setup-project.sh (dependencies, configuration and build in one script).
exec bash "$(dirname "$0")/setup-project.sh" "$@"
