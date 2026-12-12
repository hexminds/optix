import type { DefaultTheme } from 'vitepress'

const siteName = 'optix'

// Simplified Chinese locale data: navigation labels, sidebar labels, and
// theme strings. This is the only file outside docs/zh-Hans that may contain
// Chinese, because the labels are user-visible data rather than prose.

export const breadcrumbHome = '首页'

export const nav: DefaultTheme.NavItem[] = [
  { text: '首页', link: '/zh-Hans/' },
  { text: '指南', link: '/zh-Hans/guide/getting-started' },
  { text: 'API', link: '/zh-Hans/api/overview' },
  { text: '示例', link: '/zh-Hans/examples/' },
  {
    text: '支持',
    items: [
      {
        text: '赞助项目',
        link: 'https://github.com/sponsors/muhammad-fiaz'
      },
      {
        text: '请我喝咖啡',
        link: 'https://buymeacoffee.com/muhammadfiaz'
      }
    ]
  },
  {
    text: 'v0.1.0',
    items: []
  }
]

export const sidebar: DefaultTheme.SidebarItem[] = [
  {
    text: '入门',
    items: [
      { text: '快速开始', link: '/zh-Hans/guide/getting-started' },
      { text: '安装', link: '/zh-Hans/guide/installation' },
      { text: '五分钟上手', link: '/zh-Hans/guide/quick-start' },
      { text: '完整使用指南', link: '/zh-Hans/guide/usage-guide' },
      { text: '项目脚手架', link: '/zh-Hans/guide/project-scaffolding' }
    ]
  },
  {
    text: '指南',
    items: [
      { text: '总览', link: '/zh-Hans/guide/overview' },
      { text: '解析器', link: '/zh-Hans/guide/parser' },
      { text: '参数', link: '/zh-Hans/guide/arguments' },
      { text: '选项', link: '/zh-Hans/guide/options' },
      { text: '位置参数', link: '/zh-Hans/guide/positional' },
      { text: '类型', link: '/zh-Hans/guide/types' },
      { text: '动作', link: '/zh-Hans/guide/actions' },
      { text: '校验器', link: '/zh-Hans/guide/validators' },
      { text: '参数组', link: '/zh-Hans/guide/groups' },
      { text: '子命令', link: '/zh-Hans/guide/subcommands' },
      { text: '帮助信息排版', link: '/zh-Hans/guide/help-formatting' },
      { text: '错误处理', link: '/zh-Hans/guide/error-handling' },
      { text: '内存管理', link: '/zh-Hans/guide/memory' },
      { text: '环境变量', link: '/zh-Hans/guide/env-vars' },
      { text: '配置文件', link: '/zh-Hans/guide/config-files' },
      { text: 'Shell 补全', link: '/zh-Hans/guide/shell-completion' },
      { text: 'Unicode', link: '/zh-Hans/guide/unicode' },
      { text: '自定义分配器', link: '/zh-Hans/guide/custom-allocators' },
      { text: '彩色输出', link: '/zh-Hans/guide/color' },
      { text: '线程安全', link: '/zh-Hans/guide/thread' },
      { text: '惰性默认值', link: '/zh-Hans/guide/lazy' },
      { text: '批量注册', link: '/zh-Hans/guide/batch' },
      { text: 'JSON 导出', link: '/zh-Hans/guide/json' },
      { text: 'Man Page 生成', link: '/zh-Hans/guide/manpage' },
      { text: '国际化（i18n）', link: '/zh-Hans/guide/i18n' },
      { text: '插件系统', link: '/zh-Hans/guide/plugin' },
      { text: '性能', link: '/zh-Hans/guide/performance' },
      { text: '内部实现', link: '/zh-Hans/guide/internals' },
      { text: '与 getopt 对比', link: '/zh-Hans/guide/getopt-comparison' },
      { text: '与 argparse 对比', link: '/zh-Hans/guide/argparse-comparison' },
      { text: '进阶用法', link: '/zh-Hans/guide/advanced' }
    ]
  },
  {
    text: 'API 参考',
    items: [
      { text: '总览', link: '/zh-Hans/api/overview' },
      { text: '解析器', link: '/zh-Hans/api/parser' },
      { text: '选项', link: '/zh-Hans/api/options' },
      { text: '命名空间 / 结果', link: '/zh-Hans/api/namespace' },
      { text: '参数组', link: '/zh-Hans/api/groups' },
      { text: '子命令', link: '/zh-Hans/api/commands' },
      { text: '互斥组', link: '/zh-Hans/api/mutex' },
      { text: '校验器', link: '/zh-Hans/api/validators' },
      { text: '扩展校验器', link: '/zh-Hans/api/validator-extra' },
      { text: '动作', link: '/zh-Hans/api/actions' },
      { text: '输出排版', link: '/zh-Hans/api/format' },
      { text: '内存', link: '/zh-Hans/api/memory' },
      { text: '错误', link: '/zh-Hans/api/errors' },
      { text: '配置', link: '/zh-Hans/api/config' },
      { text: '补全', link: '/zh-Hans/api/completion' },
      { text: '版本', link: '/zh-Hans/api/version' },
      { text: '颜色', link: '/zh-Hans/api/color' },
      { text: '线程安全', link: '/zh-Hans/api/thread' },
      { text: '惰性默认值', link: '/zh-Hans/api/lazy' },
      { text: '批量注册', link: '/zh-Hans/api/batch' },
      { text: 'JSON 导出', link: '/zh-Hans/api/json' },
      { text: 'Man Page', link: '/zh-Hans/api/manpage' },
      { text: 'i18n', link: '/zh-Hans/api/i18n' },
      { text: '插件系统', link: '/zh-Hans/api/plugin' },
      { text: 'Unicode', link: '/zh-Hans/api/unicode' }
    ]
  },
  {
    text: '示例',
    items: [
      { text: '总览', link: '/zh-Hans/examples/' },
      { text: '基础用法', link: '/zh-Hans/examples/basic' },
      { text: '开关与标志', link: '/zh-Hans/examples/flags' },
      { text: '选项与类型', link: '/zh-Hans/examples/options' },
      { text: '子命令', link: '/zh-Hans/examples/subcommands' },
      { text: '校验器', link: '/zh-Hans/examples/validators' },
      { text: '参数组', link: '/zh-Hans/examples/groups' },
      { text: '枚举', link: '/zh-Hans/examples/enums' },
      { text: '数组与列表', link: '/zh-Hans/examples/arrays' },
      { text: '错误处理', link: '/zh-Hans/examples/error-handling' },
      { text: '环境变量与配置', link: '/zh-Hans/examples/env-config' },
      { text: '进阶特性', link: '/zh-Hans/examples/advanced' },
      { text: '大型 CLI 应用', link: '/zh-Hans/examples/large-cli' },
      { text: 'C++ 集成', link: '/zh-Hans/examples/cpp' }
    ]
  },
  {
    text: '资源',
    items: [
      { text: '常见问题', link: '/zh-Hans/guide/faq' },
      { text: '贡献指南', link: '/zh-Hans/guide/contributing' }
    ]
  }
]

export const locale = {
    label: '简体中文',
    lang: 'zh-Hans',
    title: `${siteName} 中文文档`,
    description: '面向现代应用的生产级 C/C++ 命令行参数解析库',
    themeConfig: {
      nav,
      sidebar,
      editLink: {
        pattern: 'https://github.com/hexminds/optix/edit/master/docs/zh-Hans/:path',
        text: '在 GitHub 上编辑此页'
      },
      footer: {
        message: '基于 MIT 许可证发布。',
        copyright: 'Copyright © 2026 Muhammad Fiaz'
      },
      darkModeSwitchLabel: '外观',
      lightModeSwitchTitle: '切换到浅色模式',
      darkModeSwitchTitle: '切换到深色模式',
      returnToTopLabel: '回到顶部',
      sidebarMenuLabel: '菜单',
      docFooter: { prev: '上一篇', next: '下一篇' },
      outline: { label: '本页目录', level: [2, 3] },
      langMenuLabel: '切换语言'
    }
  }
