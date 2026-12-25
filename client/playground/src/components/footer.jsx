const links = [
    { label: 'GitHub', href: 'https://github.com/hmannase17/IRIS-Compiler-with-Playground' },
    { label: 'LinkedIn', href: 'https://www.linkedin.com/in/hansrajmannase/' },
    { label: 'Editor', href: 'https://www.npmjs.com/package/@monaco-editor/react' },
]

export default function Footer() {
    return (
        <footer className="border-t border-line bg-surface">
            <nav aria-label="Footer" className="mx-auto flex max-w-7xl flex-wrap justify-center gap-x-6 gap-y-2 px-4 py-3 text-xs font-medium text-muted sm:px-6 sm:text-sm">
                {links.map(({ label, href }) => (
                    <a key={label} href={href} target="_blank"
                        className="underline-offset-4 hover:text-accent hover:underline focus-visible:outline-2 focus-visible:outline-offset-4 focus-visible:outline-accent"
                    >
                        {label}
                    </a>
                ))}
            </nav>
        </footer>
    )
}
