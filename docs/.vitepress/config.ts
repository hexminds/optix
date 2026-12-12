import { defineConfig } from 'vitepress'
import llmstxt from 'vitepress-plugin-llms'
import { breadcrumbHome as zhBreadcrumbHome, locale as zhHans } from './locales/zh-Hans'

const siteName = 'optix'
const siteDescription = 'Production-quality C/C++ argument parsing library for modern applications'
const siteUrl = 'https://hexminds.github.io'
const siteBase = '/optix/'
const defaultOgImage = `${siteUrl}${siteBase}logo.svg`

function toDocPath(relativePath: string): string {
  const normalized = relativePath.replace(/\\/g, '/').replace(/\.md$/, '')
  if (normalized === '' || normalized === 'index') return ''
  if (normalized.endsWith('/index')) return normalized.slice(0, -'index'.length)
  return normalized
}

function toCanonicalUrl(relativePath: string): string {
  const docPath = toDocPath(relativePath)
  if (!docPath) return `${siteUrl}${siteBase}`
  // cleanUrls is disabled: regular pages are published as .html files while
  // directory index pages keep their trailing slash.
  return docPath.endsWith('/')
    ? `${siteUrl}${siteBase}${docPath}`
    : `${siteUrl}${siteBase}${docPath}.html`
}

function toAbsoluteUrl(pathOrUrl: string): string {
  if (/^https?:\/\//i.test(pathOrUrl)) return pathOrUrl
  const cleaned = pathOrUrl.startsWith('/') ? pathOrUrl.slice(1) : pathOrUrl
  return `${siteUrl}${siteBase}${cleaned}`
}

/**
 * Every user-facing page exists twice: English at the root and Chinese under
 * /zh-Hans/. This returns both relative paths so the head can advertise hreflang
 * alternates and the breadcrumb can point at the right locale home.
 */
function localePair(relativePath: string): { en: string; zh: string } {
  const normalized = relativePath.replace(/\\/g, '/')
  // Any zh-* locale prefix is recognised, so adding zh-Hant later needs no
  // change here.
  const match = normalized.match(/^(zh(?:-[A-Za-z]+)?)(?:\/|$)/)
  if (match) {
    const prefix = match[1]
    const stripped = normalized.slice(prefix.length).replace(/^\//, '') || 'index.md'
    return { en: stripped, zh: `${prefix}/${stripped}` }
  }
  return {
    en: normalized,
    zh: normalized === 'index.md' ? 'zh-Hans/index.md' : `zh-Hans/${normalized}`,
  }
}

function toBreadcrumbHead(pageData: { relativePath: string; title?: string | null }): any[] {
  if (pageData.relativePath === '404.md') return []
  const docPath = toDocPath(pageData.relativePath)
  const parts = docPath.split('/').filter(Boolean)
  if (parts.length === 0) return []

  const isChinese = /^zh(?:-[A-Za-z]+)?(\/|$)/.test(docPath)
  const homeName = isChinese ? zhBreadcrumbHome : 'Home'

  return [
    [
      'script',
      { type: 'application/ld+json' },
      JSON.stringify({
        '@context': 'https://schema.org',
        '@type': 'BreadcrumbList',
        itemListElement: [
          {
            '@type': 'ListItem',
            position: 1,
            name: homeName,
            item: isChinese ? `${siteUrl}${siteBase}zh-Hans/` : `${siteUrl}${siteBase}`,
          },
          {
            '@type': 'ListItem',
            position: 2,
            name: pageData.title || parts[parts.length - 1],
            item: toCanonicalUrl(pageData.relativePath),
          },
        ],
      }),
    ],
  ]
}

const enNav = [
  { text: 'Home', link: '/' },
  { text: 'Guide', link: '/guide/getting-started' },
  { text: 'API', link: '/api/overview' },
  { text: 'Examples', link: '/examples/' },
  {
    text: 'Support',
    items: [
      {
        text: 'Sponsor',
        link: 'https://github.com/sponsors/muhammad-fiaz'
      },
      {
        text: 'Donate',
        link: 'https://buymeacoffee.com/muhammadfiaz'
      }
    ]
  },
  {
    text: 'v0.1.0',
    items: []
  }
]

const enSidebar = [
  {
    text: 'Introduction',
    items: [
      { text: 'Getting Started', link: '/guide/getting-started' },
      { text: 'Installation', link: '/guide/installation' },
      { text: 'Quick Start', link: '/guide/quick-start' },
      { text: 'Complete Usage Guide', link: '/guide/usage-guide' },
      { text: 'Project Scaffolding', link: '/guide/project-scaffolding' }
    ]
  },
  {
    text: 'Guide',
    items: [
      { text: 'Overview', link: '/guide/overview' },
      { text: 'Parser', link: '/guide/parser' },
      { text: 'Arguments', link: '/guide/arguments' },
      { text: 'Options', link: '/guide/options' },
      { text: 'Positional', link: '/guide/positional' },
      { text: 'Types', link: '/guide/types' },
      { text: 'Actions', link: '/guide/actions' },
      { text: 'Validators', link: '/guide/validators' },
      { text: 'Groups', link: '/guide/groups' },
      { text: 'Subcommands', link: '/guide/subcommands' },
      { text: 'Help Formatting', link: '/guide/help-formatting' },
      { text: 'Error Handling', link: '/guide/error-handling' },
      { text: 'Memory Management', link: '/guide/memory' },
      { text: 'Environment Variables', link: '/guide/env-vars' },
      { text: 'Config Files', link: '/guide/config-files' },
      { text: 'Shell Completion', link: '/guide/shell-completion' },
      { text: 'Unicode', link: '/guide/unicode' },
      { text: 'Custom Allocators', link: '/guide/custom-allocators' },
      { text: 'Colored Output', link: '/guide/color' },
      { text: 'Thread Safety', link: '/guide/thread' },
      { text: 'Lazy Defaults', link: '/guide/lazy' },
      { text: 'Batch Registration', link: '/guide/batch' },
      { text: 'JSON Export', link: '/guide/json' },
      { text: 'Man Page Generation', link: '/guide/manpage' },
      { text: 'i18n / Localization', link: '/guide/i18n' },
      { text: 'Plugin System', link: '/guide/plugin' },
      { text: 'Performance', link: '/guide/performance' },
      { text: 'Internals', link: '/guide/internals' },
      { text: 'getopt Comparison', link: '/guide/getopt-comparison' },
      { text: 'argparse Comparison', link: '/guide/argparse-comparison' },
      { text: 'Advanced Usage', link: '/guide/advanced' }
    ]
  },
  {
    text: 'API Reference',
    items: [
      { text: 'Overview', link: '/api/overview' },
      { text: 'Parser', link: '/api/parser' },
      { text: 'Options', link: '/api/options' },
      { text: 'Namespace / Result', link: '/api/namespace' },
      { text: 'Groups', link: '/api/groups' },
      { text: 'Commands', link: '/api/commands' },
      { text: 'Mutex Groups', link: '/api/mutex' },
      { text: 'Validators', link: '/api/validators' },
      { text: 'Extra Validators', link: '/api/validator-extra' },
      { text: 'Actions', link: '/api/actions' },
      { text: 'Formatting', link: '/api/format' },
      { text: 'Memory', link: '/api/memory' },
      { text: 'Errors', link: '/api/errors' },
      { text: 'Config', link: '/api/config' },
      { text: 'Completion', link: '/api/completion' },
      { text: 'Version', link: '/api/version' },
      { text: 'Color', link: '/api/color' },
      { text: 'Thread Safety', link: '/api/thread' },
      { text: 'Lazy Defaults', link: '/api/lazy' },
      { text: 'Batch Registration', link: '/api/batch' },
      { text: 'JSON Export', link: '/api/json' },
      { text: 'Man Pages', link: '/api/manpage' },
      { text: 'i18n', link: '/api/i18n' },
      { text: 'Plugin System', link: '/api/plugin' },
      { text: 'Unicode', link: '/api/unicode' }
    ]
  },
  {
    text: 'Examples',
    items: [
      { text: 'Overview', link: '/examples/' },
      { text: 'Basic Usage', link: '/examples/basic' },
      { text: 'Flags & Switches', link: '/examples/flags' },
      { text: 'Options & Types', link: '/examples/options' },
      { text: 'Subcommands', link: '/examples/subcommands' },
      { text: 'Validators', link: '/examples/validators' },
      { text: 'Groups', link: '/examples/groups' },
      { text: 'Enums', link: '/examples/enums' },
      { text: 'Arrays & Lists', link: '/examples/arrays' },
      { text: 'Error Handling', link: '/examples/error-handling' },
      { text: 'Env & Config', link: '/examples/env-config' },
      { text: 'Advanced Features', link: '/examples/advanced' },
      { text: 'Large CLI Apps', link: '/examples/large-cli' },
      { text: 'C++ Integration', link: '/examples/cpp' }
    ]
  },
  {
    text: 'Resources',
    items: [
      { text: 'FAQ', link: '/guide/faq' },
      { text: 'Contributing', link: '/guide/contributing' }
    ]
  }
]

export default defineConfig({
    title: siteName,
    description: siteDescription,
    base: siteBase,

    srcDir: '.',

    // Internal collaboration material is version-controlled but not part of
    // the published user site. Keep it out of VitePress routing and llms.txt.
    srcExclude: [
      'README.md',
      'development-status.md',
      'development-log.md',
      'development/**',
      'process/**',
      'plan/**',
      'adr/**',
      'zh-Hans/TRANSLATION.md',
    ],

    lastUpdated: true,
    cleanUrls: false,

    vite: {
      plugins: [llmstxt()]
    },

    head: [
      ['meta', { name: 'author', content: 'Muhammad Fiaz' }],
      [
        'meta',
        {
          name: 'keywords',
          content:
            'optix, C, C++, argument parsing, command-line, CLI, parser library'
        }
      ],
      ['meta', { name: 'robots', content: 'index, follow' }],

      // Favicon
      ['link', { rel: 'icon', type: 'image/svg+xml', href: `${siteBase}favicon.svg` }],
      ['link', { rel: 'manifest', href: `${siteBase}manifest.json` }],
      ['meta', { name: 'theme-color', content: '#f6f3ec', media: '(prefers-color-scheme: light)' }],
      ['meta', { name: 'theme-color', content: '#141713', media: '(prefers-color-scheme: dark)' }],

      // Open Graph
      ['meta', { property: 'og:type', content: 'website' }],
      ['meta', { property: 'og:site_name', content: siteName }],

      // Twitter Card
      ['meta', { name: 'twitter:card', content: 'summary_large_image' }],

      // Google Analytics
      [
        'script',
        {
          async: 'true',
          src: 'https://www.googletagmanager.com/gtag/js?id=G-6BVYCRK57P'
        }
      ],
      [
        'script',
        {},
        `window.dataLayer = window.dataLayer || [];
function gtag(){dataLayer.push(arguments);}
gtag('js', new Date());
gtag('config', 'G-6BVYCRK57P');`
      ],

      // Google Tag Manager
      [
        'script',
        {},
        `(function(w,d,s,l,i){w[l]=w[l]||[];w[l].push({'gtm.start':
new Date().getTime(),event:'gtm.js'});var f=d.getElementsByTagName(s)[0],
j=d.createElement(s),dl=l!='dataLayer'?'&l='+l:'';j.async=true;j.src=
'https://www.googletagmanager.com/gtm.js?id='+i+dl;f.parentNode.insertBefore(j,f);
})(window,document,'script','dataLayer','GTM-P4M9T8ZR');`
      ],

      // Google AdSense
      [
        'script',
        {
          async: 'true',
          src: 'https://pagead2.googlesyndication.com/pagead/js/adsbygoogle.js?client=ca-pub-2040560600290490',
          crossorigin: 'anonymous'
        }
      ],

      // Microsoft Clarity
      [
        'script',
        {},
        `(function(c,l,a,r,i,t,y){
          c[a]=c[a]||function(){(c[a].q=c[a].q||[]).push(arguments)};
          t=l.createElement(r);t.async=1;t.src="https://www.clarity.ms/tag/"+i;
          y=l.getElementsByTagName(r)[0];y.parentNode.insertBefore(t,y);
        })(window, document, "clarity", "script", "z5vdzih779");`
      ],

      // JSON-LD Structured Data
      [
        'script',
        { type: 'application/ld+json' },
        JSON.stringify({
          '@context': 'https://schema.org',
          '@type': 'SoftwareSourceCode',
          name: siteName,
          description: siteDescription,
          url: `${siteUrl}${siteBase}`,
          codeRepository: 'https://github.com/hexminds/optix',
          author: {
            '@type': 'Person',
            name: 'Muhammad Fiaz',
            url: 'https://muhammadfiaz.com',
            sameAs: [
              'https://github.com/muhammad-fiaz'
            ]
          },
          programmingLanguage: ['C', 'C++'],
          license: 'https://opensource.org/licenses/MIT',
          keywords: [
            'optix',
            'argument parsing',
            'command-line',
            'CLI',
            'C library'
          ]
        })
      ]
    ],
    transformHead: ({ pageData }) => {
      const frontmatterTitle = typeof pageData.frontmatter.title === 'string'
        ? pageData.frontmatter.title
        : ''
      const title = frontmatterTitle || pageData.title || siteName
      const description = typeof pageData.frontmatter.description === 'string' && pageData.frontmatter.description
        ? pageData.frontmatter.description
        : siteDescription
      const canonical = toCanonicalUrl(pageData.relativePath)
      const frontmatterOgImage = typeof pageData.frontmatter.ogImage === 'string'
        ? pageData.frontmatter.ogImage
        : ''
      const ogImage = frontmatterOgImage ? toAbsoluteUrl(frontmatterOgImage) : defaultOgImage
      const ogTitle = title === siteName ? siteName : `${title} | ${siteName}`
      const isChinese = /^zh(?:-[A-Za-z]+)?(\/|$)/.test(pageData.relativePath)
      const pair = localePair(pageData.relativePath)
      const alternates: any[] = [
        ['link', { rel: 'alternate', hreflang: 'en', href: toCanonicalUrl(pair.en) }],
        ['link', { rel: 'alternate', hreflang: 'zh-Hans', href: toCanonicalUrl(pair.zh) }],
        ['link', { rel: 'alternate', hreflang: 'x-default', href: toCanonicalUrl(pair.en) }]
      ]

      return [
        ...(pageData.relativePath === '404.md'
          ? []
          : [['link', { rel: 'canonical', href: canonical }], ...alternates]),
        ['meta', { property: 'og:title', content: ogTitle }],
        ['meta', { property: 'og:description', content: description }],
        ['meta', { property: 'og:url', content: canonical }],
        ['meta', { property: 'og:image', content: ogImage }],
        ['meta', { property: 'og:locale', content: isChinese ? 'zh_Hans' : 'en_US' }],
        ['meta', { property: 'og:locale:alternate', content: isChinese ? 'en_US' : 'zh_Hans' }],
        ['meta', { name: 'twitter:title', content: ogTitle }],
        ['meta', { name: 'twitter:description', content: description }],
        ['meta', { name: 'twitter:image', content: ogImage }],
        ...toBreadcrumbHead(pageData)
      ]
    },

    transformHtml(html) {
      const noscript = `<noscript><iframe src="https://www.googletagmanager.com/ns.html?id=GTM-P4M9T8ZR" height="0" width="0" style="display:none;visibility:hidden"></iframe></noscript>`
      return html.replace(/<body([^>]*)>/, `<body$1>\n    ${noscript}`)
    },

    themeConfig: {
      logo: '/logo.svg',
      siteTitle: 'optix',

      socialLinks: [
        { icon: 'github', link: 'https://github.com/hexminds/optix' }
      ],

      editLink: {
        pattern:
          'https://github.com/hexminds/optix/edit/master/docs/:path',
        text: 'Edit this page on GitHub'
      },

      footer: {
        message: 'Released under the MIT License.',
        copyright: 'Copyright © 2026 Muhammad Fiaz'
      },

      search: {
        provider: 'local'
      },

      darkModeSwitchLabel: 'Appearance',
      returnToTopLabel: 'Return to top',
      sidebarMenuLabel: 'Menu',
      docFooter: { prev: 'Previous page', next: 'Next page' },
      outline: { label: 'On this page', level: [2, 3] }
    },

    locales: {
      root: {
        label: 'English',
        lang: 'en-US',
        title: siteName,
        description: siteDescription,
        themeConfig: {
          nav: enNav,
          sidebar: enSidebar
        }
      },
      'zh-Hans': zhHans
    },

    sitemap: {
      hostname: 'https://hexminds.github.io/optix/'
    }
  })
