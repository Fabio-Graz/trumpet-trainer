#!/bin/bash
# AI-assisted file discovery and selection

# Configuration
AIDER_MANAGEMENT_FOLDER="aider_management" # Management folder name
VIRTUAL_ENV_FOLDER="hedunet_env"               # Python virtual environment folder



# Check if we're in a project directory (has some expected structure)
if [ ! -d ".git" ] && [ ! -d ".aider" ] && [ ! -f "README.md" ]; then
    echo "Warning: This doesn't look like a project root."
    echo "Current directory: $(pwd)"
    read -p "Continue anyway? (y/N): " -n 1 -r
    echo
    if [[ ! $REPLY =~ ^[Yy]$ ]]; then
        exit 1
    fi
fi


# Phase 1: Ensure AIDER_MANAGEMENT_FOLDER directory exists
# and get the parent directory as project root
echo "Phase 1: Setting up directories..."
mkdir -p "$AIDER_MANAGEMENT_FOLDER"



# Phase 2: Extract key decisions from previous session before creating project map
echo "Phase 2: Extracting previous session decisions..."

# Determine which chat history file to use
CHAT_HISTORY_FILE=""
if [ -f .aider.chat.history.md ]; then
    CHAT_HISTORY_FILE=".aider.chat.history.md"
    echo "   Found aider chat history: $CHAT_HISTORY_FILE"
else
    echo "   No previous session found (neither .aider.chat.history.md nor $AIDER_MANAGEMENT_FOLDER/running_chat.md exists)"
    # Create an empty file to avoid errors
    touch "$AIDER_MANAGEMENT_FOLDER/key_decisions.md"
fi

if [ -n "$CHAT_HISTORY_FILE" ]; then
    # Extract just the important decisions, not the whole conversation
    grep -i -A2 -B2 "decision\|agreed\|plan\|todo\|fix\|implement\|change\|update\|modif\|added\|modified\|created\|refactor\|feat\|fix:" "$CHAT_HISTORY_FILE" \
        | head -50 > "$AIDER_MANAGEMENT_FOLDER/key_decisions.md"
    echo "   Key decisions saved: $AIDER_MANAGEMENT_FOLDER/key_decisions.md"
    DECISION_COUNT=$(wc -l < "$AIDER_MANAGEMENT_FOLDER/key_decisions.md")
    echo "   Found $DECISION_COUNT lines of key decisions"
fi

# Phase 3: Generate detailed project map
echo "Phase 3: Analyzing project structure..."
echo "   Current directory: $(pwd)"
echo "   Directory exists: $(ls -la | head -5)"
PROJECT_MAP="$AIDER_MANAGEMENT_FOLDER/project_map_$(date +%s).txt"

{
    # Tree-like structure (if tree command exists)
    if command -v tree &> /dev/null; then
        echo "```"
        tree -L 4 -I ".git|node_modules|__pycache__|.venv|*.pyc|$VIRTUAL_ENV_FOLDER|$AIDER_MANAGEMENT_FOLDER" . 2>/dev/null || echo "tree command failed or no output"
        echo "```"
    else
        echo "```"
        # Simple directory listing - exclude $AIDER_MANAGEMENT_FOLDER and $VIRTUAL_ENV_FOLDER
        # First, get all directories up to depth 4
        dirs=$(find . -maxdepth 4 -type d ! -path "./.git/*" ! -path "./node_modules/*" ! -path "./__pycache__/*" ! -path "./$VIRTUAL_ENV_FOLDER/*" ! -path "./$AIDER_MANAGEMENT_FOLDER/*" 2>/dev/null | sort)
        if [ -z "$dirs" ]; then
            echo "No directories found with exclusions"
            echo "Showing all directories (max 30):"
            find . -maxdepth 4 -type d 2>/dev/null | sort | head -30
        else
            echo "$dirs"
        fi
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

    echo "| Extension | Type | Count | Example Files |"
    echo "|-----------|------|-------|---------------|"
    for ext_type in "${EXTENSIONS[@]}"; do
        ext="${ext_type%%:*}"
        type="${ext_type##*:}"
        # Limit search depth and exclude virtual environments
        # Get files and count separately
        files_list=$(find . -maxdepth 6 -name "*.$ext" -type f ! -path "./$VIRTUAL_ENV_FOLDER/*" ! -path "./.git/*" ! -path "./node_modules/*" ! -path "./__pycache__/*" ! -path "./$AIDER_MANAGEMENT_FOLDER/*" 2>/dev/null)
        # Count non-empty lines
        count=0
        if [ -n "$files_list" ]; then
            count=$(echo "$files_list" | wc -l)
        fi
        if [ $count -gt 0 ]; then
            # Get first 3 files for examples
            examples=$(echo "$files_list" | head -3 | sed 's|^\./||' | while read line; do echo -n "$line; "; done | sed 's/; $//')
            if [ -z "$examples" ]; then
                examples="(none shown)"
            fi
            echo "| .$ext | $type | $count | $examples |"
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
    important_files=""
    for pattern in "${IMPORTANT_PATTERNS[@]}"; do
        found=$(find . -name "$pattern" -maxdepth 6 -type f ! -path "./$VIRTUAL_ENV_FOLDER/*" ! -path "./.git/*" ! -path "./$AIDER_MANAGEMENT_FOLDER/*" 2>/dev/null | head -5)
        if [ -n "$found" ]; then
            important_files="${important_files}${found}"$'\n'
        fi
    done
    if [ -n "$important_files" ]; then
        echo "$important_files" | sort -u | sed 's/^/- /'
    else
        echo "  (none found)"
    fi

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
        find . -type f -mtime -7 ! -path "./$VIRTUAL_ENV_FOLDER/*" ! -path "./.git/*" ! -path "./node_modules/*" ! -path "./$AIDER_MANAGEMENT_FOLDER/*" 2>/dev/null | head -10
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



# Phase 5: Deactivate conda environment and activate
# virtual environment

conda deactivate

source "$VIRTUAL_ENV_FOLDER/bin/activate"

echo "Activated virtual env at $VIRTUAL_ENV_FOLDER"
echo ""



# Phase 6: Start aider with the map
echo "Phase 5: Starting AI-assisted session..."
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
    exit 0
}

# Set up trap for SIGINT (Ctrl+C) and normal exit
trap cleanup EXIT

# Check if we have any additional arguments to pass to aider
if [ $# -gt 0 ]; then
    echo "Passing additional arguments to aider: $*"
    aider "$PROJECT_MAP" "$@"
else
    aider "$PROJECT_MAP"
fi

# Note: cleanup will be called automatically when aider exits
# due to the EXIT trap
