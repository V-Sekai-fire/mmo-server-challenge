# hidama-logic-language

The hidama logic language: `include/relengine/RelEngine.h` evaluates rules-as-data over facts, generic
over the NetphysTxn concept. It reads facts and rules only through hidama-logic-store's API and owns no
keys.

Header-only, C++20, no FoundationDB and no Flow. The store is vendored at
`third_party/hidama-logic-store` (git subtree, squashed); CI checks that the vendored tree is the store
at the commit the squash names. Consumers link `hidama::logic_language`.

The code comes from V-Sekai-fire/datasource-foundationdb, which keeps its history. Apache-2.0, see LICENSE.
