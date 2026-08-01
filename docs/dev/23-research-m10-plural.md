# M10 显式 Locale 复数规则调研

系统 locale 会引入全局状态和可重复性问题，因此 clib 采用调用方显式传入 locale 名称的静态规则表。首版覆盖 one、French/Portuguese、Slavic、Czech/Slovak、Polish 和 CJK 单形式规则，未知语言回退为二形式规则。
