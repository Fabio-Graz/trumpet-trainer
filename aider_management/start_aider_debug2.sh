#!/bin/bash
# Fixed version that works with or without Git

# Configuration
AIDER_MANAGEMENT_FOLDER="aider_management"
VIRTUAL_ENV_FOLDER="rag_env"

# Get script location and project root
SCRIPT_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"

echo "Project root: $PROJECT_ROOT"
echo ""

# Phase 1: Virtual environment setup
if [[ -n "$CONDA_DEFAULT_ENV" ]]; then
    echo "Deactivating conda environment: $CONDA_DEFAULT_ENV"
    if command -v conda &> /dev/null; then
        conda deactivate 2>/dev/null || true
    fi
fi

if [ -d "$PROJECT_ROOT/$VIRTUAL_ENV_FOLDER" ] && [ -f "$PROJECT_ROOT/$VIRTUAL_ENV_FOLDER/bin/activate" ]; then
    echo "Activating virtual environment: $VIRTUAL_ENV_FOLDER"
    source "$PROJECT_ROOT/$VIRTUAL_ENV_FOLDER/bin/activate"
fi

echo ""

# Phase 2: Create project map
mkdir -p "$PROJECT_ROOT/$AIDER_MANAGEMENT_FOLDER"
TIMESTAMP=$(date +%s)
PROJECT_MAP="$PROJECT_ROOT/$AIDER_MANAGEMENT_FOLDER/project_map_$TIMESTAMP.txt"

# Check if tree is installed
if ! command -v tree &> /dev/null; then
    echo "Error: 'tree' command not found."
    exit 1
fi

# Build exclusion pattern
EXCLUDE_PATTERN=".git|node_modules|__pycache__|*.pyc|.venv|.env|$VIRTUAL_ENV_FOLDER|$AIDER_MANAGEMENT_FOLDER"

# Create map
{
    echo "# Project Structure"
    echo "Generated: $(date)"
    echo "Project root: $PROJECT_ROOT"
    echo ""
    echo "## Directory Tree"
    echo ""
    (cd "$PROJECT_ROOT" && tree -a -I "$EXCLUDE_PATTERN" --dirsfirst)
} > "$PROJECT_MAP"

echo "✅ Project map created: $PROJECT_MAP"
echo ""

# Phase 3: Check if git repo exists
if [ -d "$PROJECT_ROOT/.git" ]; then
    echo "✅ Git repository detected"
    GIT_REPO_FLAG=""
else
    echo "⚠️  No Git repository detected - will use absolute paths"
    GIT_REPO_FLAG="--no-git"
fi

echo ""

# Phase 4: Display prompt
echo "================================================"
echo "COPY THIS PROMPT AND PASTE IT IN AIDER:"
echo "================================================"
cat << PROMPT_END

I've just started a new aider session. Please analyze the project structure and help me identify the most important files to add to the context for effective pair programming.

Here's what I need you to do:

0. **Project Type Identification**: Look at the project structure, file types, and key files to determine what kind of project this is

1. **File Recommendations**: Suggest 10-15 of the most important files to add to the context

2. **Specific Commands**: Provide exact \`/add\` commands I can use to load these files

3. **Starting Point**: Suggest where we should begin

Project root: $PROJECT_ROOT

PROMPT_END
echo "================================================"
echo ""

# Phase 5: Launch aider with correct working directory
echo "Starting aider from project root..."
cd "$PROJECT_ROOT"
echo "Current directory: $(pwd)"
echo ""

# SOLUTION: Use different approaches based on git presence
if [ -d "$PROJECT_ROOT/.git" ]; then
    # With git, aider can use relative paths
    RELATIVE_MAP="${AIDER_MANAGEMENT_FOLDER}/$(basename "$PROJECT_MAP")"
    echo "Using relative path: $RELATIVE_MAP"
    aider "$RELATIVE_MAP" --no-gitignore
else
    # Without git, use absolute path and set working directory explicitly
    echo "Using absolute path with --no-git flag"
    aider "$PROJECT_MAP" --no-git --no-gitignore
fi