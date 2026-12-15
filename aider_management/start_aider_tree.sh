#!/bin/bash
# Tree-based version - scans from parent directory when script is in subfolder

# Configuration
AIDER_MANAGEMENT_FOLDER="aider_management" # Management folder name
VIRTUAL_ENV_FOLDER="rag_env"               # Python virtual environment folder

# Get the directory where this script is located
SCRIPT_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"

# Determine the project root (parent of script directory if script is in management folder)
if [[ "$(basename "$SCRIPT_DIR")" == "$AIDER_MANAGEMENT_FOLDER" ]]; then
    PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"
else
    # If script is not in management folder, assume current directory is project root
    PROJECT_ROOT="$(pwd)"
fi

echo "Script location: $SCRIPT_DIR"
echo "Project root: $PROJECT_ROOT"
echo ""






# Phase 1: Check for virtual environment
echo "Phase 1: Checking virtual environment..."

# Deactivate conda if active
if [[ -n "$CONDA_DEFAULT_ENV" ]]; then
    echo "  Deactivating conda environment: $CONDA_DEFAULT_ENV"
    if command -v conda &> /dev/null; then
        conda deactivate 2>/dev/null || true
    fi
fi

# Check for and activate virtual environment
if [ -d "$PROJECT_ROOT/$VIRTUAL_ENV_FOLDER" ] && [ -f "$PROJECT_ROOT/$VIRTUAL_ENV_FOLDER/bin/activate" ]; then
    echo "  Found virtual environment: $VIRTUAL_ENV_FOLDER"
    source "$PROJECT_ROOT/$VIRTUAL_ENV_FOLDER/bin/activate"
    echo "  ✅ Activated $VIRTUAL_ENV_FOLDER"
else
    echo "  ⚠️  Virtual environment '$VIRTUAL_ENV_FOLDER' not found"
    echo "  Proceeding with current Python environment"
fi

echo ""


# Phase 2: Extract key decisions from previous session before creating project map
echo "Phase 2: Extracting previous session decisions..."

# Determine which chat history file to use
CHAT_HISTORY_FILE=""
if [ -f .aider.chat.history.md ]; then
    CHAT_HISTORY_FILE=".aider.chat.history.md"
    echo "   Found aider chat history: $CHAT_HISTORY_FILE"
else
    echo "   No previous session found (neither .aider.chat.history.md nor .aider/running_chat.md exists)"
    # Create an empty file to avoid errors
    touch .aider/key_decisions.md
fi

if [ -n "$CHAT_HISTORY_FILE" ]; then
    # Extract just the important decisions, not the whole conversation
    grep -i -A2 -B2 "decision\|agreed\|plan\|todo\|fix\|implement\|change\|update\|modif\|added\|modified\|created\|refactor\|feat\|fix:" "$CHAT_HISTORY_FILE" \
        | head -50 > .aider/key_decisions.md
    echo "   Key decisions saved: .aider/key_decisions.md"
    DECISION_COUNT=$(wc -l < .aider/key_decisions.md)
    echo "   Found $DECISION_COUNT lines of key decisions"
fi


# Phase 3: Create project map
echo "Phase 3: Creating project map..."


# Check if tree is installed
if ! command -v tree &> /dev/null; then
    echo "Error: 'tree' command not found. Please install it first."
    echo "sudo apt-get install tree"
    exit 1
fi

# Create management folder (in project root)
mkdir -p "$PROJECT_ROOT/$AIDER_MANAGEMENT_FOLDER"

# Generate timestamp
TIMESTAMP=$(date +%s)
PROJECT_MAP="$PROJECT_ROOT/$AIDER_MANAGEMENT_FOLDER/project_map_$TIMESTAMP.txt"

# Change to project root for tree scanning
cd "$PROJECT_ROOT"

# Build exclusion pattern for tree command
# Add virtual env folder to exclusions
EXCLUDE_PATTERN=".git|node_modules|__pycache__|*.pyc|.venv|.env|$VIRTUAL_ENV_FOLDER|$AIDER_MANAGEMENT_FOLDER"

echo "Excluding: $EXCLUDE_PATTERN"
echo ""



# Create map
{
    echo "# Project Structure"
    echo "Generated: $(date)"
    echo "Project root: $PROJECT_ROOT"
    echo "Virtual env excluded: $VIRTUAL_ENV_FOLDER"
    echo ""
    echo "## Directory Tree (excluding $VIRTUAL_ENV_FOLDER)"
    echo ""

    tree -a -I "$EXCLUDE_PATTERN" --dirsfirst

    echo ""
    echo "## Root Directory Files"
    echo ""
    ls -la | grep -v "^total" | grep -v "\.$" | head -30 | sed 's/^/  /'

} > "$PROJECT_MAP"

echo "✅ Project map created: $PROJECT_MAP"
echo "Map size: $(wc -l < "$PROJECT_MAP") lines"
echo ""




# Phase 4: Display analysis prompt
echo "Phase 4: Displaying analysis prompt..."
echo ""
echo "================================================"
echo "COPY THE FOLLOWING PROMPT AND PASTE IT IN AIDER:"
echo "================================================"
echo ""
cat << 'PROMPT_END'

I've just started a new aider session. Please analyze the project structure and help me identify the most important files to add to the context for effective pair programming.

Here's what I need you to do:

0. **Project Type Identification**: Look at the project structure, file types, and key files to determine what kind of project this is (web app, library, data science, etc.)

1. **Previous Session Review**: Check if there are any key decisions from previous sessions that we should maintain consistency with

2. **File Recommendations**: Suggest 10-15 of the most important files to add to the context, prioritizing:
   - Core application logic
   - Configuration files
   - Key data models or schemas
   - Main entry points
   - Recent changes or active development areas

3. **Specific Commands**: Provide exact `/add` commands I can use to load these files

4. **Starting Point**: Suggest where we should begin our pair programming session based on the project's current state

Please be specific and actionable in your recommendations. I'll wait for your analysis before proceeding.

PROMPT_END
echo ""
echo "================================================"
echo ""








echo ""
echo "Phase 6: Starting AI-assisted session..."
echo ""
echo "Once aider starts, paste the above prompt when you see the '>' prompt."
echo "The AI will then analyze the project and suggest files to add."
echo ""

# Function to handle cleanup
cleanup() {
    echo ""
    read -p "Delete the project map file? (y/N): " -n 1 -r
    echo ""
    if [[ $REPLY =~ ^[Yy]$ ]]; then
        rm -f "$PROJECT_MAP"
        echo "Map file deleted."
    fi
    # Deactivate local virtual environment if we activated one
    if [[ -n "$LOCAL_VENV" ]] && [[ -n "$VIRTUAL_ENV" ]]; then
        deactivate
        echo "Deactivated virtual environment"
    fi
    exit 0
}

# Set up trap for SIGINT (Ctrl+C) and normal exit
trap cleanup EXIT

# CRITICAL FIX: Change to project root before running aider
cd "$PROJECT_ROOT"
echo "DEBUG: Changed to directory: $(pwd)"
echo "DEBUG: Command to execute: aider \"$PROJECT_MAP\" --no-gitignore"
aider "$PROJECT_MAP" --no-gitignore


# Note: cleanup will be called automatically when aider exits
# due to the EXIT trap




