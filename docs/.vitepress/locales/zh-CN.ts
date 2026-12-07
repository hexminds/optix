import type { DefaultTheme } from 'vitepress'

const siteName = 'optix'

// Simplified Chinese locale data: navigation labels, sidebar labels, and
// theme strings. This is the only file outside docs/zh-CN that may contain
// Chinese, because the labels are user-visible data rather than prose.

export const breadcrumbHome = '首页'

export const nav: DefaultTheme.NavItem[] = [
  { text: '首页', link: '/zh-CN/' },
  { text: '指南', link: '/zh-CN/guide/getting-started' },
  { text: 'API', link: '/zh-CN/api/overview' },
  { text: '示例', link: '/zh-CN/examples/' },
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
      { text: '快速开始', link: '/zh-CN/guide/getting-started' },
      { text: '安装', link: '/zh-CN/guide/installation' },
      { text: '五分钟上手', link: '/zh-CN/guide/quick-start' },
      { text: '完整使用指南', link: '/zh-CN/guide/usage-guide' },
      { text: '项目脚手架', link: '/zh-CN/guide/project-scaffolding' }
    ]
  },
  {
    text: '指南',
    items: [
      { text: '总览', link: '/zh-CN/guide/overview' },
      { text: '解析器', link: '/zh-CN/guide/parser' },
      { text: '参数', link: '/zh-CN/guide/arguments' },
      { text: '选项', link: '/zh-CN/guide/options' },
      { text: '位置参数', link: '/zh-CN/guide/positional' },
      { text: '类型', link: '/zh-CN/guide/types' },
      { text: '动作', link: '/zh-CN/guide/actions' },
      { text: '校验器', link: '/zh-CN/guide/validators' },
      { text: '参数组', link: '/zh-CN/guide/groups' },
      { text: '子命令', link: '/zh-CN/guide/subcommands' },
      { text: '帮助信息排版', link: '/zh-CN/guide/help-formatting' },
      { text: '错误处理', link: '/zh-CN/guide/error-handling' },
      { text: '内存管理', link: '/zh-CN/guide/memory' },
      { text: '环境变量', link: '/zh-CN/guide/env-vars' },
      { text: '配置文件', link: '/zh-CN/guide/config-files' },
      { text: 'Shell 补全', link: '/zh-CN/guide/shell-completion' },
      { text: 'Unicode', link: '/zh-CN/guide/unicode' },
      { text: '自定义分配器', link: '/zh-CN/guide/custom-allocators' },
      { text: '彩色输出', link: '/zh-CN/guide/color' },
      { text: '线程安全', link: '/zh-CN/guide/thread' },
      { text: '惰性默认值', link: '/zh-CN/guide/lazy' },
      { text: '批量注册', link: '/zh-CN/guide/batch' },
      { text: 'JSON 导出', link: '/zh-CN/guide/json' },
      { text: 'Man Page 生成', link: '/zh-CN/guide/manpage' },
      { text: '国际化（i18n）', link: '/zh-CN/guide/i18n' },
      { text: '插件系统', link: '/zh-CN/guide/plugin' },
      { text: '性能', link: '/zh-CN/guide/performance' },
      { text: '内部实现', link: '/zh-CN/guide/internals' },
      { text: '与 getopt 对比', link: '/zh-CN/guide/getopt-comparison' },
      { text: '与 argparse 对比', link: '/zh-CN/guide/argparse-comparison' },
      { text: '进阶用法', link: '/zh-CN/guide/advanced' }
    ]
  },
  {
    text: 'API 参考',
    items: [
      { text: '总览', link: '/zh-CN/api/overview' },
      { text: '解析器', link: '/zh-CN/api/parser' },
      { text: '选项', link: '/zh-CN/api/options' },
      { text: '命名空间 / 结果', link: '/zh-CN/api/namespace' },
      { text: '参数组', link: '/zh-CN/api/groups' },
      { text: '子命令', link: '/zh-CN/api/commands' },
      { text: '互斥组', link: '/zh-CN/api/mutex' },
      { text: '校验器', link: '/zh-CN/api/validators' },
      { text: '扩展校验器', link: '/zh-CN/api/validator-extra' },
      { text: '动作', link: '/zh-CN/api/actions' },
      { text: '输出排版', link: '/zh-CN/api/format' },
      { text: '内存', link: '/zh-CN/api/memory' },
      { text: '错误', link: '/zh-CN/api/errors' },
      { text: '配置', link: '/zh-CN/api/config' },
      { text: '补全', link: '/zh-CN/api/completion' },
      { text: '版本', link: '/zh-CN/api/version' },
      { text: '颜色', link: '/zh-CN/api/color' },
      { text: '线程安全', link: '/zh-CN/api/thread' },
      { text: '惰性默认值', link: '/zh-CN/api/lazy' },
      { text: '批量注册', link: '/zh-CN/api/batch' },
      { text: 'JSON 导出', link: '/zh-CN/api/json' },
      { text: 'Man Page', link: '/zh-CN/api/manpage' },
      { text: 'i18n', link: '/zh-CN/api/i18n' },
      { text: '插件系统', link: '/zh-CN/api/plugin' },
      { text: 'Unicode', link: '/zh-CN/api/unicode' }
    ]
  },
  {
    text: '示例',
    items: [
      { text: '总览', link: '/zh-CN/examples/' },
      { text: '基础用法', link: '/zh-CN/examples/basic' },
      { text: '开关与标志', link: '/zh-CN/examples/flags' },
      { text: '选项与类型', link: '/zh-CN/examples/options' },
      { text: '子命令', link: '/zh-CN/examples/subcommands' },
      { text: '校验器', link: '/zh-CN/examples/validators' },
      { text: '参数组', link: '/zh-CN/examples/groups' },
      { text: '枚举', link: '/zh-CN/examples/enums' },
      { text: '数组与列表', link: '/zh-CN/examples/arrays' },
      { text: '错误处理', link: '/zh-CN/examples/error-handling' },
      { text: '环境变量与配置', link: '/zh-CN/examples/env-config' },
      { text: '进阶特性', link: '/zh-CN/examples/advanced' },
      { text: '大型 CLI 应用', link: '/zh-CN/examples/large-cli' },
      { text: 'C++ 集成', link: '/zh-CN/examples/cpp' }
    ]
  },
  {
    text: '资源',
    items: [
      { text: '常见问题', link: '/zh-CN/guide/faq' },
      { text: '贡献指南', link: '/zh-CN/guide/contributing' }
    ]
  }
]

export const locale = {
    label: '简体中文',
    lang: 'zh-CN',
    title: `${siteName} 中文文档`,
    description: '面向现代应用的生产级 C/C++ 命令行参数解析库',
    themeConfig: {
      nav,
      sidebar,
      editLink: {
        pattern: 'https://github.com/hexminds/optix/edit/master/docs/zh-CN/:path',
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
