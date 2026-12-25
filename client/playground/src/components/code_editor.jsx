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
}


function defineEditorThemes(monaco) {
    const styles = getComputedStyle(document.documentElement)
    const surface = styles.getPropertyValue('--iris-surface').trim()

    monaco.editor.defineTheme('iris-dark', {  // Dark theme
        base: 'vs-dark',
        inherit: true,

        rules: [
            {
                token: 'keyword',
                foreground: 'F28B82',
                fontStyle: 'bold'
            },
            {
                token: 'type',
                foreground: '82AAFF',
                fontStyle: 'bold'
            },
            {
                token: 'identifier',
                foreground: 'DCE6F2'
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
                foreground: '91A4BD',
                fontStyle: 'italic'
            },
            {
                token: 'operator',
                foreground: '89CFF0'
            },
            {
                token: 'operator.logical',
                foreground: 'F28B82',
                fontStyle: 'bold'
            },
            {
                token: 'operator.arrow',
                foreground: 'FFD580',
                fontStyle: 'bold'
            },
            {
                token: 'delimiter',
                foreground: 'CBD5E1'
            },
            {
                token: 'invalid',
                foreground: 'FF7070',
                fontStyle: 'underline'
            }
        ],

        colors: {
            'editor.background': '#253245',
            'editor.foreground': '#DCE6F2',
            'editorGutter.background': '#253245',
            'editor.lineHighlightBackground': '#304158',
            'editorLineNumber.foreground': '#AFC1D9',
            'editorLineNumber.activeForeground': '#FFFFFF',
            'editorCursor.foreground': '#A8C8FF',
            'editor.selectionBackground': '#405A7A',
            'editor.inactiveSelectionBackground': '#354863',
            'editorIndentGuide.background1': '#394B63',
            'editorIndentGuide.activeBackground1': '#6884A6'
        }
    })

    monaco.editor.defineTheme('iris-light', { // Light theme
        base: 'vs',
        inherit: true,
        rules: [
            {
                token: 'keyword',
                foreground: '842043',
                fontStyle: 'bold'
            },
            {
                token: 'type',
                foreground: '123F89',
                fontStyle: 'bold'
            },
            {
                token: 'identifier',
                foreground: '1D3046'
            },
            {
                token: 'predefined',
                foreground: '693D08'
            },
            {
                token: 'number',
                foreground: '903013'
            },
            {
                token: 'string',
                foreground: '125334'
            },
            {
                token: 'comment',
                foreground: '414F62',
                fontStyle: 'italic'
            },
            {
                token: 'operator',
                foreground: '14486A'
            },
            {
                token: 'operator.logical',
                foreground: '842043',
                fontStyle: 'bold'
            },
            {
                token: 'operator.arrow',
                foreground: '693D08',
                fontStyle: 'bold'
            },
            {
                token: 'delimiter',
                foreground: '394658'
            },
            {
                token: 'invalid',
                foreground: 'A30E25',
                fontStyle: 'underline'
            }
        ],

        colors: {
            'editor.background': surface,
            'editor.foreground': '#1D3046',
            'editorGutter.background': surface,
            'editor.lineHighlightBackground':
                styles.getPropertyValue('--iris-canvas').trim(),
            'editorLineNumber.foreground':
                styles.getPropertyValue('--iris-muted').trim(),
            'editorLineNumber.activeForeground': '#102B50',
            'editorCursor.foreground': '#123F89',
            'editor.selectionBackground': '#A6BFE2',
            'editor.inactiveSelectionBackground': '#BECDE0',
            'editorIndentGuide.background1': '#B1BDCF',
            'editorIndentGuide.activeBackground1': '#7387A4'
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
                fontSize: 16,
                fontFamily: 'Consolas, monospace',
                fontWeight: '400',
                lineHeight: 20,
                letterSpacing: 0.5,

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