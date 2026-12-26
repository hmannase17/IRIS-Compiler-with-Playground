import Editor from '@monaco-editor/react'

function defineEditor(monaco) {
    if (!monaco.languages.getLanguages().some(lang => lang.id === 'iris')) { // Register IRIS language
        monaco.languages.register({
            id: 'iris',
            extensions: ['.iris'],
            aliases: ['IRIS', 'iris']
        })

        monaco.languages.setMonarchTokensProvider('iris', { // Define tokenization rules
            defaultToken: 'invalid',
            keywords: [
                'return', 'if', 'elseif', 'else',
                'while', 'for', 'from', 'to',
                'step', 'getout', 'skip'
            ],
            typeKeywords: ['int', 'ch', 'flt', 'void'],
            logicalOperators: ['AND', 'OR', 'XOR', 'NAND', 'NOT'],
            builtins: ['print', 'get', 'max', 'min'],
            brackets: [
                { open: '{', close: '}', token: 'delimiter.curly' },
                { open: '(', close: ')', token: 'delimiter.parenthesis' }
            ],
            tokenizer: {
                root: [
                    [/[ \t]+/, 'white'],// Whitespaces
                    [/\*\*/, 'comment', '@comment'], // Comments
                    [/[a-zA-Z][a-zA-Z0-9_]*(?=\s*(\(|->))/, { // Function names
                        cases: {
                            '@keywords': 'keyword',
                            '@typeKeywords': 'type',
                            '@logicalOperators': 'operator.logical',
                            '@builtins': 'predefined',
                            '@default': 'function'
                        }
                    }],
                    [/[a-zA-Z][a-zA-Z0-9_]*/,  { // Keywords and identifiers
                        cases: {
                            '@keywords': 'keyword',
                            '@typeKeywords': 'type',
                            '@logicalOperators': 'operator.logical',
                            '@builtins': 'predefined',
                            '@default': 'identifier'
                        }
                    }],
                    // Numerical literals
                    [/\d+\.\d*/, 'number.float'],
                    [/\d+/, 'number'],

                    [/"[^"]*"/, 'string'], // String literals
                    [/'[^']'/, 'string.char'], // Character literals
                    [/"[^"]*$/, 'invalid'], // Unterminated strings
                    [/->/, 'operator.arrow'], // Function arrow
                    [/\+\+|--|\+=|-=|\*=|\/=|==|!=|>=|<=/, 'operator'], // Double operators
                    [/[+\-*/=<>]/, 'operator'], // Single operators
                    [/[(){}]/, '@brackets'], // Brackets
                    [/[;,]/, 'delimiter']  // Delimiters
                ],
                comment: [
                    [/\*\*/, 'comment', '@pop'],
                    [/[^*]+/, 'comment'],
                    [/\*/, 'comment']
                ]
            }
        })

        monaco.languages.setLanguageConfiguration('iris', {  // Language configuration
            comments: { blockComment: ['**', '**']},
            brackets: [['{', '}'], ['(', ')']],

            autoClosingPairs: [
                {
                    open: '{',
                    close: '}',
                    notIn: ['string', 'comment']
                },
                {
                    open: '(',
                    close: ')',
                    notIn: ['string', 'comment']
                },
                {
                    open: '"',
                    close: '"',
                    notIn: ['string', 'comment']
                },
                {
                    open: "'",
                    close: "'",
                    notIn: ['string', 'comment']
                }
            ],

            surroundingPairs: [
                { open: '{', close: '}' },
                { open: '(', close: ')' },
                { open: '"', close: '"' },
                { open: "'", close: "'" }
            ],

            indentationRules: {
                increaseIndentPattern: /^.*\{\s*$/,
                decreaseIndentPattern: /^\s*\}/
            },
        })
    }
    defineEditorThemes(monaco)  //call this to set the theme

    // Measure again once the web font has loaded, so the cursor stays aligned
    Promise.all([
        document.fonts.load('400 15px "JetBrains Mono"'),
        document.fonts.load('700 15px "JetBrains Mono"')
    ]).then(() => monaco.editor.remeasureFonts())
}


function defineEditorThemes(monaco) {
    const styles = getComputedStyle(document.documentElement)
    const color = name => styles.getPropertyValue(name).trim().replace(/^#([a-f\d])([a-f\d])([a-f\d])$/i, '#$1$1$2$2$3$3')
    // Production CSS may shorten hex colors. Monaco needs six digits.
    const surface = color('--iris-surface')

    monaco.editor.defineTheme('iris-dark', {  // Dark theme
        base: 'vs-dark',
        inherit: true,

        rules: [
            {
                token: 'keyword',
                foreground: 'C4A7FF',
                fontStyle: 'bold'
            },
            {
                token: 'type',
                foreground: '5EEAD4',
                fontStyle: 'bold'
            },
            {
                token: 'identifier',
                foreground: 'E6E8EF'
            },
            {
                token: 'function',
                foreground: '82AAFF'
            },
            {
                token: 'predefined',
                foreground: 'FFD580'
            },
            {
                token: 'number',
                foreground: 'F6AD7B'
            },
            {
                token: 'string',
                foreground: 'A8D5A2'
            },
            {
                token: 'comment',
                foreground: '8B94A7',
                fontStyle: 'italic'
            },
            {
                token: 'operator',
                foreground: '9AA3B2'
            },
            {
                token: 'operator.logical',
                foreground: 'C4A7FF',
                fontStyle: 'bold'
            },
            {
                token: 'operator.arrow',
                foreground: 'A5A0FF',
                fontStyle: 'bold'
            },
            {
                token: 'delimiter',
                foreground: '9AA3B2'
            },
            {
                token: 'invalid',
                foreground: 'FF7070',
                fontStyle: 'underline'
            }
        ],

        colors: {
            'editor.background': '#171A23',
            'editor.foreground': '#E6E8EF',
            'editorGutter.background': '#171A23',
            'editor.lineHighlightBackground': '#1F2330',
            'editorLineNumber.foreground': '#6B7385',
            'editorLineNumber.activeForeground': '#E6E8EF',
            'editorCursor.foreground': '#A5A0FF',
            'editor.selectionBackground': '#3A3F6B',
            'editor.inactiveSelectionBackground': '#2C3050',
            'editorIndentGuide.background1': '#2A2F3C',
            'editorIndentGuide.activeBackground1': '#4B5266',
            'editorBracketHighlight.foreground1': '#9AA3B2',
            'editorBracketHighlight.foreground2': '#A5A0FF',
            'editorBracketHighlight.foreground3': '#5EEAD4',
            'editorBracketHighlight.foreground4': '#9AA3B2',
            'editorBracketHighlight.foreground5': '#A5A0FF',
            'editorBracketHighlight.foreground6': '#5EEAD4'
        }
    })

    monaco.editor.defineTheme('iris-light', { // Light theme
        base: 'vs',
        inherit: true,
        rules: [
            {
                token: 'keyword',
                foreground: '7C3AED',
                fontStyle: 'bold'
            },
            {
                token: 'type',
                foreground: '0F766E',
                fontStyle: 'bold'
            },
            {
                token: 'identifier',
                foreground: '1F2328'
            },
            {
                token: 'function',
                foreground: '1D4ED8'
            },
            {
                token: 'predefined',
                foreground: '9D174D'
            },
            {
                token: 'number',
                foreground: 'B45309'
            },
            {
                token: 'string',
                foreground: '15803D'
            },
            {
                token: 'comment',
                foreground: '6B7280',
                fontStyle: 'italic'
            },
            {
                token: 'operator',
                foreground: '59636E'
            },
            {
                token: 'operator.logical',
                foreground: '7C3AED',
                fontStyle: 'bold'
            },
            {
                token: 'operator.arrow',
                foreground: '4F46E5',
                fontStyle: 'bold'
            },
            {
                token: 'delimiter',
                foreground: '59636E'
            },
            {
                token: 'invalid',
                foreground: 'A30E25',
                fontStyle: 'underline'
            }
        ],

        colors: {
            'editor.background': surface,
            'editor.foreground': '#1F2328',
            'editorGutter.background': surface,
            'editor.lineHighlightBackground':
                color('--iris-canvas'),
            'editorLineNumber.foreground':
                color('--iris-muted'),
            'editorLineNumber.activeForeground': '#1F2328',
            'editorCursor.foreground': '#4F46E5',
            'editor.selectionBackground': '#D5D8FB',
            'editor.inactiveSelectionBackground': '#E6E8FC',
            'editorIndentGuide.background1': '#E4E8EC',
            'editorIndentGuide.activeBackground1': '#AEB6C0',
            'editorBracketHighlight.foreground1': '#59636E',
            'editorBracketHighlight.foreground2': '#4F46E5',
            'editorBracketHighlight.foreground3': '#0F766E',
            'editorBracketHighlight.foreground4': '#59636E',
            'editorBracketHighlight.foreground5': '#4F46E5',
            'editorBracketHighlight.foreground6': '#0F766E'
        }
    })
}

export default function CodeEditor({ theme, code, setCode }) {

    return (
        <Editor
            height="100%"
            width="100%"
            beforeMount={defineEditor}  // set up the editor
            theme={theme === 'dark' ? 'iris-dark' : 'iris-light'}
            defaultLanguage="iris"
            value={code}  // initial value
            onChange={(value) => setCode(value ?? '')}  // to get the value of the editor and store it in state
            options={{
                // Typography
                fontSize: 15,
                fontFamily: '"JetBrains Mono", Consolas, monospace',
                fontWeight: '400',
                lineHeight: 25,
                letterSpacing: 0,

                // Indentation
                tabSize: 4,
                insertSpaces: true,
                detectIndentation: false,
                autoIndent: 'full',

                automaticLayout: true,

                minimap: { enabled: false  },  // side traversal block

                padding: {
                    top: 12,
                    bottom: 12
                },

                // Cursor
                cursorBlinking: 'smooth',
                cursorSmoothCaretAnimation: 'on',
                cursorStyle: 'line',

                // Scrolling
                smoothScrolling: true,
                scrollBeyondLastLine: false,

                scrollbar: {
                    verticalScrollbarSize: 8,
                    horizontalScrollbarSize: 8
                },

                // Brackets
                autoClosingBrackets: 'languageDefined',
                autoClosingQuotes: 'languageDefined',

                bracketPairColorization: { enabled: true },

                guides: {
                    indentation: true,
                    bracketPairs: true,
                    highlightActiveIndentation: true
                },

                // Editor behaviour
                lineNumbers: 'on',
                lineNumbersMinChars: 3,
                renderLineHighlight: 'all',
                renderWhitespace: 'selection',
                matchBrackets: 'always',
                roundedSelection: true,
                folding: true,
                wordWrap: 'off'
            }}
        />
    )
}