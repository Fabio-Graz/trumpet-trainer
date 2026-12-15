#!/bin/bash
# AI-assisted file discovery and selection

# Configuration variables - adjust these for different projects
VIRTUAL_ENV_FOLDER="rag_env"      # Change this to your virtual environment folder name
AIDER_MANAGEMENT_FOLDER="aider_management"  # Change this to your management folder name

# Get the directory where this script is located
SCRIPT_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"

# If the script is in the aider_management directory, change to the parent directory
if [[ "$(basename "$SCRIPT_DIR")" == "$AIDER_MANAGEMENT_FOLDER" ]]; then
    cd "$(dirname "$SCRIPT_DIR")"
    echo "Changed to parent directory: $(pwd)"
fi

# Phase 1: Ensure .aider directory exists
echo "Phase 1: Setting up directories..."
mkdir -p "$AIDER_MANAGEMENT_FOLDER"

# Phase 2: Extract key decisions from previous session before creating project map
echo "Phase 2: Extracting previous session decisions..."

# Determine which chat history file to use
CHAT_HISTORY_FILE=""
if [ -f .aider.chat.history.md ]; then
    CHAT_HISTORY_FILE=".aider.chat.history.md"
    echo "   Found aider chat history: $CHAT_HISTORY_FILE"
elif [ -f .aider/chat.history.md ]; then
    CHAT_HISTORY_FILE=".aider/chat.history.md"
    echo "   Found aider chat history: $CHAT_HISTORY_FILE"
else
    echo "   No previous session found (checked .aider.chat.history.md and .aider/chat.history.md)"
    # Create an empty file to avoid errors
    touch "$AIDER_MANAGEMENT_FOLDER/key_decisions.md"
fi

if [ -n "$CHAT_HISTORY_FILE" ]; then
    # Extract just the important decisions, not the whole conversation
    # Look for patterns that indicate decisions, agreements, or important notes
    {
        # Extract lines with decision-related keywords
        grep -i -E "(decision|agreed|plan|todo|fix|implement|change|update|modif|added|modified|created|refactor|feat|fix:|note:|important)" "$CHAT_HISTORY_FILE" | \
        grep -v "^#" | head -30
        
        # Also get context around these keywords
        echo ""
        echo "--- Additional context from previous session ---"
        grep -i -B1 -A1 "decision\|agreed\|plan" "$CHAT_HISTORY_FILE" | head -20
    } > "$AIDER_MANAGEMENT_FOLDER/key_decisions.md"
    
    echo "   Key decisions saved: $AIDER_MANAGEMENT_FOLDER/key_decisions.md"
    DECISION_COUNT=$(wc -l < "$AIDER_MANAGEMENT_FOLDER/key_decisions.md")
    echo "   Found $DECISION_COUNT lines of key decisions"
fi

# Phase 3: Generate detailed project map
echo "Phase 3: Analyzing project structure..."
PROJECT_MAP="$AIDER_MANAGEMENT_FOLDER/project_map_$(date +%s).txt"

{
    echo "# AI ASSISTANT: Project Analysis Request"
    echo ""
    echo "Please help me understand this project structure and identify"
    echo "the most important files to add to the context for pair programming."
    echo ""
    echo "## PROJECT STRUCTURE"
    echo ""

    # Tree-like structure (if tree command exists)
    if command -v tree &> /dev/null; then
        echo "```"
        tree -L 3 -I '.git|node_modules|__pycache__|.venv|*.pyc' .
        echo "```"
    else
        echo "```"
        find . -type d ! -path "./.git/*" ! -path "./node_modules/*" ! -path "./__pycache__/*" ! -path "./.aider/*" 2>/dev/null | sort | sed 's|/[^/]*$|/|' | uniq
        echo "```"
    fi

    echo ""
    echo "## FILE TYPE SUMMARY"
    echo ""

    # Common file extensions by project type
    EXTENSIONS=(
        "py:Python"
        "js:JavaScript"
        "ts:TypeScript"
        "jsx:React JSX"
        "tsx:React TSX"
        "html:HTML"
        "css:CSS"
        "scss:SASS"
        "java:Java"
        "cpp:C++"
        "c:C"
        "go:Go"
        "rs:Rust"
        "rb:Ruby"
        "php:PHP"
        "swift:Swift"
        "kt:Kotlin"
        "dart:Dart"
        "json:JSON"
        "yaml:YAML"
        "yml:YAML"
        "toml:TOML"
        "xml:XML"
        "md:Markdown"
        "txt:Text"
        "sh:Shell"
        "Dockerfile:Docker"
        "Makefile:Make"
        "R:R language"
        "ipynb:Jupyter"
        "sql:SQL"
        "tex:LaTeX"
    )

    echo "| Extension | Type | Count |"
    echo "|-----------|------|-------|"
    for ext_type in "${EXTENSIONS[@]}"; do
        ext="${ext_type%%:*}"
        type="${ext_type##*:}"
        count=$(find . -name "*.$ext" -type f 2>/dev/null | wc -l)
        if [ $count -gt 0 ]; then
            echo "| .$ext | $type | $count |"
        fi
    done

    echo ""
    echo "## KEY FILES FOUND"
    echo ""

    # Look for common important file patterns
    IMPORTANT_PATTERNS=(
        "README*"
        "CONTRIBUTING*"
        "LICENSE*"
        "package.json"
        "pyproject.toml"
        "requirements.txt"
        "setup.py"
        "Cargo.toml"
        "go.mod"
        "composer.json"
        "Gemfile"
        "*.gemspec"
        "pom.xml"
        "build.gradle"
        "*.proj"
        "*.sln"
        "Makefile"
        "CMakeLists.txt"
        "Dockerfile*"
        "docker-compose*"
        ".env*"
        "config*"
        "settings*"
        "*.config"
        "webpack*"
        "vite*"
        "rollup*"
    )

    echo "### Configuration/Build Files:"
    for pattern in "${IMPORTANT_PATTERNS[@]}"; do
        find . -name "$pattern" -maxdepth 3 -type f 2>/dev/null | head -5
    done | sort -u | sed 's/^/- /'

    echo ""
    echo "## RECENT ACTIVITY"
    echo ""

    if [ -d .git ] && git rev-parse --git-dir > /dev/null 2>&1; then
        echo "### Recent Commits:"
        git log --oneline -n 5 2>/dev/null || echo "  (git history unavailable)"
        echo ""
        echo "### Current Changes:"
        git status --short 2>/dev/null | head -10 || echo "  (no changes)"
    else
        echo "### Recently Modified Files:"
        find . -type f -mtime -7 ! -path "*/.*/*" ! -path "*/node_modules/*" ! -path "./.aider/*" 2>/dev/null | head -10
    fi

    echo ""
    echo "## PREVIOUS SESSION KEY DECISIONS"
    echo ""
    
    # Check if we have key decisions from previous session
    if [ -f "$AIDER_MANAGEMENT_FOLDER/key_decisions.md" ] && [ -s "$AIDER_MANAGEMENT_FOLDER/key_decisions.md" ]; then
        echo "The following key decisions were identified from the previous aider session:"
        echo ""
        cat "$AIDER_MANAGEMENT_FOLDER/key_decisions.md"
    else
        echo "No previous session decisions found or file is empty."
        echo "This appears to be a new session or no key decisions were extracted."
    fi
    

} > "$PROJECT_MAP"

echo "✅ Created detailed project map"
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

# Phase 5: Set up local virtual environment
echo "Phase 5: Setting up local virtual environment..."
echo ""

# Deactivate conda if active
if [[ -n "$CONDA_DEFAULT_ENV" ]]; then
    echo "Deactivating conda environment: $CONDA_DEFAULT_ENV"
    # Try to deactivate conda if conda command is available
    if command -v conda &> /dev/null; then
        conda deactivate 2>/dev/null || true
    fi
fi

# Look for local virtual environment - prioritize the configured virtual environment
LOCAL_VENV=""
# First check for the configured virtual environment specifically
if [[ -d "$VIRTUAL_ENV_FOLDER" ]] && [[ -f "$VIRTUAL_ENV_FOLDER/bin/activate" ]]; then
    LOCAL_VENV="$VIRTUAL_ENV_FOLDER"
    echo "Found specified virtual environment: $VIRTUAL_ENV_FOLDER"
else
    # Fall back to other common names
    for venv_name in "venv" ".venv" "env"; do
        if [[ -d "$venv_name" ]] && [[ -f "$venv_name/bin/activate" ]]; then
            LOCAL_VENV="$venv_name"
            break
        fi
    done
fi

if [[ -n "$LOCAL_VENV" ]]; then
    echo "Found local virtual environment: $LOCAL_VENV"
    # Get absolute path to activate script
    ACTIVATE_SCRIPT="$(pwd)/$LOCAL_VENV/bin/activate"
    if [[ -f "$ACTIVATE_SCRIPT" ]]; then
        source "$ACTIVATE_SCRIPT"
        echo "Activated $LOCAL_VENV"
    else
        echo "Warning: Activation script not found at $ACTIVATE_SCRIPT"
        echo "Proceeding with current Python environment"
    fi
else
    echo "No local virtual environment found (checked $VIRTUAL_ENV_FOLDER, venv, .venv, env directories)"
    echo "Proceeding with current Python environment"
fi

echo ""

# Phase 6: Start aider with the map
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

# Check if we have any additional arguments to pass to aider
if [ $# -gt 0 ]; then
    echo "Passing additional arguments to aider: $*"
    aider "$PROJECT_MAP" --no-gitignore "$@"
else
    aider "$PROJECT_MAP" --no-gitignore
fi

# Note: cleanup will be called automatically when aider exits
# due to the EXIT trap
