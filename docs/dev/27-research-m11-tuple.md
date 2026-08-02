# M11 Variant Tuple 调研

Tuple 是不依赖类型签名即可稳定提供的第一种复合值：对象拥有每个子值的引用，读取返回子值新引用。首版不强制同质元素，也不加入 Builder、Iterator 或序列化。
