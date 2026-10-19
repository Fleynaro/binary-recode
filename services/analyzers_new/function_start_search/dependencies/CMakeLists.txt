# Source-backed Function Start pattern search dependencies.
find_package(pugixml CONFIG REQUIRED)
target_link_libraries(analyzers_new_shared PUBLIC pugixml::pugixml)
target_sources(analyzers_new_shared PUBLIC FILE_SET function_start_dependency_modules TYPE CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES
    src/CharacterData.cppm
    src/JavaCharacter.cppm
    src/XmlElementImpl.cppm
    src/XmlPullParser.cppm
    src/AbstractXmlPullParser.cppm
    src/InputStream.cppm
    src/ResourceFile.cppm
    src/SpecXmlUtils.cppm
    src/NonThreadedXmlPullParserImpl.cppm
    src/RegexMatcher.cppm
    src/RegexPattern.cppm
    src/JavaRegex.cppm
    src/BytePattern.cppm
    src/DittedBitSequence.cppm
    src/Match.cppm
    src/ByteSequence.cppm
    src/ExtendedByteSequence.cppm
    src/InputStreamBufferByteSequence.cppm
    src/BulkPatternSearcher.cppm
    src/PatternTypes.cppm
    src/PostRule.cppm
    src/MatchAction.cppm
    src/PatternFactory.cppm
    src/AlignRule.cppm
    src/Pattern.cppm
    src/PatternPairSet.cppm
    src/AddressMatch.cppm
    src/MemoryBytePatternSearcher.cppm
    src/ProgramDecisionTree.cppm
    src/Patterns.cppm
    src/AnalyzerAdapter.cppm
    src/BytePatterns.cppm
)
