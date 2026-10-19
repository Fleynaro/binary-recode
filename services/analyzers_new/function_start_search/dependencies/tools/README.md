# Character Primitive Data Generation

[CharacterDataGenerator.java](CharacterDataGenerator.java) exhaustively records all 65,536 UTF-16 `char` results of the active JDK's `Character.getNumericValue` and `Character.isWhitespace`. These Java standard-library primitives are used by the original ditted-sequence parser. The generated [native data module](../src/CharacterData.cppm) contains compact exact ranges; the native analyzer never starts Java.

Run `java CharacterDataGenerator.java ../src/CharacterData.cppm` with the same JDK used by the reference oracle. The generated header records that runtime version. This development utility is not a runtime bridge or an analyzer unit test. See the [dependency module](../README.md), [port evidence](../GHIDRA_PORT.md), [native sources](../src/README.md), and [owning analyzer build](../../CMakeLists.txt).
