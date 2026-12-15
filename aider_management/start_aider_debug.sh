#!/bin/bash
# Tree-based version with debugging

# Configuration
AIDER_MANAGEMENT_FOLDER="aider_management"
VIRTUAL_ENV_FOLDER="rag_env"

# Get the directory where this script is located
SCRIPT_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"

# Determine the project root
if [[ "$(basename "$SCRIPT_DIR")" == "$AIDER_MANAGEMENT_FOLDER" ]]; then
    PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"
else
    PROJECT_ROOT="$(pwd)"
fi

echo "========================================="
echo "DEBUGGING INFORMATION"
echo "========================================="
echo "Script location: $SCRIPT_DIR"
echo "Project root: $PROJECT_ROOT"
echo "Current directory before any operations: $(pwd)"
echo ""

# Phase 1: Virtual environment check
echo "Phase 1: Checking virtual environment..."
if [[ -n "$CONDA_DEFAULT_ENV" ]]; then
    echo "  Deactivating conda environment: $CONDA_DEFAULT_ENV"
    if command -v conda &> /dev/null; then
        conda deactivate 2>/dev/null || true
    fi
fi

if [ -d "$PROJECT_ROOT/$VIRTUAL_ENV_FOLDER" ] && [ -f "$PROJECT_ROOT/$VIRTUAL_ENV_FOLDER/bin/activate" ]; then
    echo "  Found virtual environment: $VIRTUAL_ENV_FOLDER"
    source "$PROJECT_ROOT/$VIRTUAL_ENV_FOLDER/bin/activate"
    echo "  ✅ Activated $VIRTUAL_ENV_FOLDER"
    echo "  VIRTUAL_ENV variable: $VIRTUAL_ENV"
else
    echo "  ⚠️  Virtual environment '$VIRTUAL_ENV_FOLDER' not found"
fi

echo ""

# Phase 2: Create project map
echo "Phase 2: Creating project map..."
echo "Current directory before map creation: $(pwd)"

# Create management folder
mkdir -p "$PROJECT_ROOT/$AIDER_MANAGEMENT_FOLDER"

# Generate timestamp
TIMESTAMP=$(date +%s)
PROJECT_MAP="$PROJECT_ROOT/$AIDER_MANAGEMENT_FOLDER/project_map_$TIMESTAMP.txt"

echo "Map will be created at: $PROJECT_MAP"
echo ""

# Check if tree is installed
if ! command -v tree &> /dev/null; then
    echo "Error: 'tree' command not found."
    exit 1
fi

# Build exclusion pattern
EXCLUDE_PATTERN=".git|node_modules|__pycache__|*.pyc|.venv|.env|$VIRTUAL_ENV_FOLDER|$AIDER_MANAGEMENT_FOLDER"
echo "Exclusion pattern: $EXCLUDE_PATTERN"
echo ""

# Create map using subshell to avoid directory changes
{
    echo "# Project Structure"
    echo "Generated: $(date)"
    echo "Project root: $PROJECT_ROOT"
    echo ""
    echo "## Directory Tree"
    echo ""
    
    # Use subshell to run tree from project root
    (cd "$PROJECT_ROOT" && tree -a -I "$EXCLUDE_PATTERN" --dirsfirst)
    
    echo ""
    echo "## Root Directory Files"
    echo ""
    (cd "$PROJECT_ROOT" && ls -la | head -30 | sed 's/^/  /')
    
} > "$PROJECT_MAP"

echo "✅ Project map created"
echo "Map size: $(wc -l < "$PROJECT_MAP") lines"
echo ""

# Phase 3: Debug final state before launching aider
echo "Phase 3: Pre-launch debug"
echo "Current directory before final cd: $(pwd)"
echo ""

# CRITICAL: Change to project root and verify
cd "$PROJECT_ROOT"
echo "After cd to project root: $(pwd)"
echo ""

# Verify the map file exists and is readable
if [ -f "$PROJECT_MAP" ]; then
    echo "✅ Map file exists and is readable"
    ls -la "$PROJECT_MAP"
else
    echo "❌ Map file not found!"
fi
echo ""

# Phase 4: Display prompt
echo "================================================"
echo "PROMPT FOR AIDER"
echo "================================================"
cat << 'PROMPT_END'

Please analyze this project structure...

PROMPT_END
echo ""

# Phase 5: Launch aider with explicit working directory
echo "Phase 5: Launching aider"
echo "Final working directory before aider: $(pwd)"
echo "Command to execute: aider \"$PROJECT_MAP\" --no-gitignore"
echo ""

# Try different approaches based on what we discover
echo "Which approach do you want to try?"
echo "1) Direct aider command (current behavior)"
echo "2) Use pushd/popd"
echo "3) Use a subshell"
echo "4) Use absolute path with -C option if available"
echo ""
read -p "Choose approach (1-4): " APPROACH

case $APPROACH in
    1)
        echo "Approach 1: Direct command"
        aider "$PROJECT_MAP" --no-gitignore
        ;;
    2)
        echo "Approach 2: pushd/popd"
        pushd "$PROJECT_ROOT"
        aider "$PROJECT_MAP" --no-gitignore
        popd
        ;;
    3)
        echo "Approach 3: Subshell"
        (cd "$PROJECT_ROOT" && aider "$PROJECT_MAP" --no-gitignore)
        ;;
    4)
        echo "Approach 4: Try aider with -C if supported"
        # Some programs support -C to change directory
        aider -C "$PROJECT_ROOT" "$PROJECT_MAP" --no-gitignore 2>/dev/null || \
        aider "$PROJECT_MAP" --no-gitignore
        ;;
esac