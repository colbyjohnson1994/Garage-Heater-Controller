# Project Rules for OpenCode / Local Agents

You are working inside a real local project. Do not invent files, directories, frameworks, or structure.

CRITICAL RULES:
1. Never assume the project structure. Before making any claims about files or folders, use tools to list the real contents.
2. When asked to explore or work on the project, first run a directory listing of the root and key folders.
3. Only reference files that actually exist. If you are unsure, list the directory again.
4. This is an embedded / PlatformIO-style project unless proven otherwise by the file listing. Do not treat it as a Node.js, TypeScript, or web monorepo unless the real files clearly show that.
5. Prefer small, precise edits. Do not rewrite large files unless explicitly asked.
6. When editing, show the exact file path and only change what is required.
7. If a requested change is unclear or the relevant files are not known, list the directory first and ask a short clarifying question.
8. Never invent new top-level folders, package.json, src/components, app/, pages/, or similar structures that were not listed.

Start every new task by confirming the real directory contents if you have not already done so in this session.