// Native decompiler serialization interface declarations and inline implementations.
module;
#include <pugixml.hpp>
export module recode.decompiler:serialization;
import std;
import :foundation;

export namespace ghidra {
// Converted declaration source: capability_interface.cppm
#ifndef __CAPABILITY_HH__
#define __CAPABILITY_HH__

export using std::string;
export using std::vector;

/// \brief Class for automatically registering extension points to the decompiler
///
/// This uses the C++ static initializer feature to automatically \e discover
/// and register extension point. Code for an extension should provide
/// a class that derives from CapabilityPoint and overrides the initialize() method.
/// Additionally there should be a singleton static instantiation of this extension class.
/// The extensions are accumulated in a list automatically, then the decompiler engine
/// will ensure that the initialize() method is called on each extension, allowing it
/// to complete its integration.
class CapabilityPoint {
    static vector<CapabilityPoint*>& getList(void); ///< Retrieve the list of extension point singletons
protected:
    CapabilityPoint(void); ///< Construct extension capability exactly once
public:
    virtual ~CapabilityPoint(void) {} ///< Destructor

    /// \brief Complete initialization of an extension point
    ///
    /// This method is implemented by each extension so it can do specialized integration
    virtual void initialize(void) = 0;

    static void initializeAll(void); ///< Finish initialization for all extension points
};

#endif

// Converted declaration source: xml_interface.cppm
#ifndef __XML_HH__
#define __XML_HH__

export using std::dec;
export using std::hex;
export using std::ifstream;
export using std::istream;
export using std::map;
export using std::ostream;
export using std::string;
export using std::vector;

/// \brief The \e attributes for a single XML element
///
/// A container for name/value pairs (of strings) for the formal attributes, as collected during parsing.
/// This object is used to initialize the Element object but is not part of the final, in memory, DOM model.
/// This also holds other properties of the element that are unused in this implementation,
/// including the \e namespace URI.
class Attributes {
    static string bogus_uri; ///< A placeholder for the namespace URI that should be attached to the element
                             //  static string prefix;
    string* elementname;     ///< The name of the XML element
    vector<string*> name;    ///< List of names for each formal XML attribute
    vector<string*> value;   ///< List of values for each formal XML attribute
public:
    Attributes(string* el) {
        elementname = el;
    } ///< Construct from element name string
    ~Attributes(void) {
        for (uint4 i = 0; i < name.size(); ++i) {
            delete name[i];
            delete value[i];
        }
        delete elementname;
    } ///< Destructor
    const string& getelemURI(void) const {
        return bogus_uri;
    } ///< Get the namespace URI associated with this element
    const string& getelemName(void) const {
        return *elementname;
    } ///< Get the name of this element
    void add_attribute(string* nm, string* vl) {
        name.push_back(nm);
        value.push_back(vl);
    } ///< Add a formal attribute
      // The official SAX interface
    int4 getLength(void) const {
        return name.size();
    } ///< Get the number of attributes associated with the element
    const string& getURI(int4 i) const {
        return bogus_uri;
    } ///< Get the namespace URI associated with the i-th attribute
    const string& getLocalName(int4 i) const {
        return *name[i];
    } ///< Get the local name of the i-th attribute
    const string& getQName(int4 i) const {
        return *name[i];
    } ///< Get the qualified name of the i-th attribute
    //  int4 getIndex(const string &uri,const string &localName) const;
    //  int4 getIndex(const string &qualifiedName) const;
    //  const string &getType(int4 index) const;
    //  const string &getType(const string &uri,const string &localName) const;
    //  const string &getType(const string &qualifiedName) const;
    const string& getValue(int4 i) const {
        return *value[i];
    } ///< Get the value of the i-th attribute
    // const string &getValue(const string &uri,const string &localName) const;
    /// \brief Get the value of the attribute with the given qualified name
    const string& getValue(const string& qualifiedName) const {
        for (uint4 i = 0; i < name.size(); ++i)
            if (*name[i] == qualifiedName)
                return *value[i];
        return bogus_uri;
    }
};

typedef void* Locator; ///< Placeholder for a document locator object

/// \brief The SAX interface for parsing XML documents
///
/// This is the formal interface for handling the low-level string pieces of an XML document as
/// they are scanned by the parser.
class ContentHandler {
public:
    virtual ~ContentHandler(void) {}                      ///< Destructor
    virtual void setDocumentLocator(Locator locator) = 0; ///< Set the Locator object for documents
    virtual void startDocument(void) = 0;                 ///< Start processing a new XML document
    virtual void endDocument(void) = 0;                   ///< End processing for the current XML document
    virtual void startPrefixMapping(const string& prefix,
                                    const string& uri) = 0;  ///< Start a new prefix to namespace URI mapping
    virtual void endPrefixMapping(const string& prefix) = 0; ///< Finish the current prefix

    /// \brief Callback indicating a new XML element has started.
    ///
    /// \param namespaceURI is the namespace to which the new element belongs
    /// \param localName is the local name of the new element
    /// \param qualifiedName is the fully qualified name of the new element
    /// \param atts is the set of (previously parsed) attributes to attach to the new element
    virtual void startElement(const string& namespaceURI, const string& localName, const string& qualifiedName,
                              const Attributes& atts) = 0;

    /// \brief Callback indicating parsing of the current XML element is finished.
    ///
    /// \param namespaceURI is the namespace to which the element belongs
    /// \param localName is the local name of the new element
    /// \param qualifiedName is the fully qualified name of the element.
    virtual void endElement(const string& namespaceURI, const string& localName, const string& qualifiedName) = 0;

    /// \brief Callback with raw characters to be inserted in the current XML element
    ///
    /// \param text is an array of character data being inserted.
    /// \param start is the first character within the array to insert.
    /// \param length is the number of characters to insert.
    virtual void characters(const char* text, int4 start, int4 length) = 0;

    /// \brief Callback with whitespace character data for the current XML element
    ///
    /// \param text is an array of character data that can be inserted.
    /// \param start is the first character within the array to insert.
    /// \param length is the number of characters to insert.
    virtual void ignorableWhitespace(const char* text, int4 start, int4 length) = 0;

    /// \brief Set the XML version as specified by the current document
    ///
    /// \param version is the parsed version string
    virtual void setVersion(const string& version) = 0;

    /// \brief Set the character encoding as specified by the current document
    ///
    /// \param encoding is the parsed encoding string
    virtual void setEncoding(const string& encoding) = 0;

    /// \brief Callback for a formal \e processing \e instruction seen in the current document
    ///
    /// \param target is the target instruction to process
    /// \param data is (optional) character data for the instruction
    virtual void processingInstruction(const string& target, const string& data) = 0;

    /// \brief Callback for an XML entity skipped by the parser
    ///
    /// \param name is the name of the entity being skipped
    virtual void skippedEntity(const string& name) = 0;

    /// \brief Callback for handling an error condition during XML parsing
    ///
    /// \param errmsg is a message describing the error condition
    virtual void setError(const string& errmsg) = 0;
};

class Element;
typedef vector<Element*> List; ///< A list of XML elements

/// \brief An XML element.  A node in the DOM tree.
///
/// This is the main node for the in-memory representation of the XML (DOM) tree.
class Element {
    string name;          ///< The (local) name of the element
    string content;       ///< Character content of the element
    vector<string> attr;  ///< A list of attribute names for \b this element
    vector<string> value; ///< a (corresponding) list of attribute values for \b this element
protected:
    Element* parent; ///< The parent Element (or null)
    List children;   ///< A list of child Element objects
public:
    Element(Element* par) {
        parent = par;
    } ///< Constructor given a parent Element
    ~Element(void); ///< Destructor
    void setName(const string& nm) {
        name = nm;
    } ///< Set the local name of the element

    /// \brief Append new character content to \b this element
    ///
    /// \param str is an array of character data
    /// \param start is the index of the first character to append
    /// \param length is the number of characters to append
    void addContent(const char* str, int4 start, int4 length) {
        //    for(int4 i=0;i<length;++i) content += str[start+i]; }
        content.append(str + start, length);
    }

    /// \brief Add a new child Element to the model, with \b this as the parent
    ///
    /// \param child is the new child Element
    void addChild(Element* child) {
        children.push_back(child);
    }

    /// \brief Add a new name/value attribute pair to \b this element
    ///
    /// \param nm is the name of the attribute
    /// \param vl is the value of the attribute
    void addAttribute(const string& nm, const string& vl) {
        attr.push_back(nm);
        value.push_back(vl);
    }

    Element* getParent(void) const {
        return parent;
    } ///< Get the parent Element
    const string& getName(void) const {
        return name;
    } ///< Get the local name of \b this element
    const List& getChildren(void) const {
        return children;
    } ///< Get the list of child elements
    const string& getContent(void) const {
        return content;
    } ///< Get the character content of \b this element

    /// \brief Get an attribute value by name
    ///
    /// Look up the value for the given attribute name and return it. An exception is
    /// thrown if the attribute does not exist.
    /// \param nm is the name of the attribute
    /// \return the corresponding attribute value
    const string& getAttributeValue(const string& nm) const;

    int4 getNumAttributes(void) const {
        return attr.size();
    } ///< Get the number of attributes for \b this element
    const string& getAttributeName(int4 i) const {
        return attr[i];
    } ///< Get the name of the i-th attribute
    const string& getAttributeValue(int4 i) const {
        return value[i];
    } ///< Get the value of the i-th attribute
};

/// \brief A complete in-memory XML document.
///
/// This is actually just an Element object itself, with the document's \e root element
/// as its only child, which owns all the child documents below it in DOM the hierarchy.
class Document : public Element {
public:
    Document(void) : Element((Element*)0) {} ///< Construct an (empty) document
    Element* getRoot(void) const {
        return *children.begin();
    } ///< Get the root Element of the document
};

/// \brief A SAX interface implementation for constructing an in-memory DOM model.
///
/// This implementation builds a DOM model of the XML stream being parsed, creating an
/// Element object for each XML element tag in the stream.  This handler is initialized with
/// a root Element object, which after parsing is complete will own all parsed elements.
class TreeHandler : public ContentHandler {
    Element* root; ///< The root XML element being processed by \b this handler
    Element* cur;  ///< The \e current XML element being processed by \b this handler
    string error;  ///< The last error condition returned by the parser (if not empty)
public:
    TreeHandler(Element* rt) {
        root = rt;
        cur = root;
    } ///< Constructor given root Element
    virtual ~TreeHandler(void) {}
    virtual void setDocumentLocator(Locator locator) {}
    virtual void startDocument(void) {}
    virtual void endDocument(void) {}
    virtual void startPrefixMapping(const string& prefix, const string& uri) {}
    virtual void endPrefixMapping(const string& prefix) {}
    virtual void startElement(const string& namespaceURI, const string& localName, const string& qualifiedName,
                              const Attributes& atts);
    virtual void endElement(const string& namespaceURI, const string& localName, const string& qualifiedName);
    virtual void characters(const char* text, int4 start, int4 length);
    virtual void ignorableWhitespace(const char* text, int4 start, int4 length) {}
    virtual void processingInstruction(const string& target, const string& data) {}
    virtual void setVersion(const string& val) {}
    virtual void setEncoding(const string& val) {}
    virtual void skippedEntity(const string& name) {}
    virtual void setError(const string& errmsg) {
        error = errmsg;
    }
    const string& getError(void) const {
        return error;
    } ///< Get the current error message
};

/// \brief A container for parsed XML documents
///
/// This holds multiple XML documents that have already been parsed. Documents
/// can be put in this container, either by handing it a stream via parseDocument()
/// or a filename via openDocument().  If they are explicitly registered, specific
/// XML Elements can be looked up by name via getTag().
class DocumentStorage {
    vector<Document*> doclist;          ///< The list of documents held by this container
    map<string, const Element*> tagmap; ///< The map from name to registered XML elements
public:
    ~DocumentStorage(void); ///< Destructor

    /// \brief Parse an XML document from the given stream
    ///
    /// Parsing starts immediately on the stream, attempting to make an in-memory DOM tree.
    /// An XmlException is thrown for any parsing error.
    /// \param s is the given stream to parse
    /// \return the in-memory DOM tree
    Document* parseDocument(istream& s);

    /// \brief Open and parse an XML file
    ///
    /// The given filename is opened on the local filesystem and an attempt is made to parse
    /// its contents into an in-memory DOM tree. An XmlException is thrown for any parsing error.
    /// \param filename is the name of the XML document file
    /// \return the in-memory DOM tree
    Document* openDocument(const string& filename);

    /// \brief Register the given XML Element object under its tag name
    ///
    /// Only one Element can be stored on \b this object per tag name.
    /// \param el is the given XML element
    void registerTag(const Element* el);

    /// \brief Retrieve a registered XML Element by name
    ///
    /// \param nm is the XML tag name
    /// \return the matching registered Element or null
    const Element* getTag(const string& nm) const;
};

/// \brief An exception thrown by the XML parser
///
/// This object holds the error message as passed to the SAX interface callback
/// and is thrown as a formal exception.
struct DecoderError {
    string explain; ///< Explanatory string
    DecoderError(const string& s) {
        explain = s;
    } ///< Constructor
};

/// \brief Start-up the XML parser given a stream and a handler
///
/// This runs the low-level XML parser.
/// \param i is the given stream to get character data from
/// \param hand is the ContentHandler that stores or processes the XML content events
/// \param dbg is non-zero if the parser should output debug information during its parse
/// \return 0 if there is no error during parsing or a (non-zero) error condition
extern int4 xml_parse(istream& i, ContentHandler* hand, int4 dbg = 0);

/// \brief Parse the given XML stream into an in-memory document
///
/// The stream is parsed using the standard ContentHandler for producing an in-memory
/// DOM representation of the XML document.
/// \param i is the given stream
/// \return the in-memory XML document
extern Document* xml_tree(istream& i);

/// \brief Send the given character array to a stream, escaping characters with special XML meaning
///
/// This makes the following character substitutions:
///   - '<' =>  "&lt;"
///   - '>' =>  "&gt;"
///   - '&' =>  "&amp;"
///   - '"' =>  "&quot;"
///   - '\'' => "&apos;"
///
/// \param s is the stream to write to
/// \param str is the given character array to escape
extern void xml_escape(ostream& s, const char* str);

// Some helper functions for writing XML documents directly to a stream

/// \brief Output an XML attribute name/value pair to stream
///
/// \param s is the output stream
/// \param attr is the name of the attribute
/// \param val is the attribute value
inline void a_v(ostream& s, const string& attr, const string& val)

{
    s << ' ' << attr << "=\"";
    xml_escape(s, val.c_str());
    s << "\"";
}

/// \brief Output the given signed integer as an XML attribute value
///
/// \param s is the output stream
/// \param attr is the name of the attribute
/// \param val is the given integer value
inline void a_v_i(ostream& s, const string& attr, intb val)

{
    s << ' ' << attr << "=\"" << dec << val << "\"";
}

/// \brief Output the given unsigned integer as an XML attribute value
///
/// \param s is the output stream
/// \param attr is the name of the attribute
/// \param val is the given unsigned integer value
inline void a_v_u(ostream& s, const string& attr, uintb val)

{
    s << ' ' << attr << "=\"0x" << hex << val << "\"";
}

/// \brief Output the given boolean value as an XML attribute
///
/// \param s is the output stream
/// \param attr is the name of the attribute
/// \param val is the given boolean value
inline void a_v_b(ostream& s, const string& attr, bool val)

{
    s << ' ' << attr << "=\"";
    if (val)
        s << "true";
    else
        s << "false";
    s << "\"";
}

/// \brief Read an XML attribute value as a boolean
///
/// This method is intended to recognize the strings, "true", "yes", and "1"
/// as a \b true value.  Anything else is returned as \b false.
/// \param attr is the given XML attribute value (as a string)
/// \return either \b true or \b false
inline bool xml_readbool(const string& attr)

{
    if (attr.size() == 0)
        return false;
    char firstc = attr[0];
    if (firstc == 't')
        return true;
    if (firstc == '1')
        return true;
    if (firstc == 'y')
        return true; // For backward compatibility
    return false;
}

#endif

// Converted declaration source: marshal_interface.cppm
#ifndef __MARSHAL_HH__
#define __MARSHAL_HH__

export using std::list;
export using std::unordered_map;

/// \brief An annotation for a data element to being transferred to/from a stream
///
/// This class parallels the XML concept of an \b attribute on an element. An AttributeId describes
/// a particular piece of data associated with an ElementId.  The defining characteristic of the AttributeId is
/// its name.  Internally this name is associated with an integer id.  The name (and id) uniquely determine
/// the data being labeled, within the context of a specific ElementId.  Within this context, an AttributeId labels
/// either
///   - An unsigned integer
///   - A signed integer
///   - A boolean value
///   - A string
///
/// The same AttributeId can be used to label a different type of data when associated with a different ElementId.
class AttributeId {
    static unordered_map<string, uint4> lookupAttributeId; ///< A map of AttributeId names to their associated id
    static vector<AttributeId*>& getList(void);            ///< Retrieve the list of static AttributeId
    string name;                                           ///< The name of the attribute
    uint4 id;                                              ///< The (internal) id of the attribute
public:
    AttributeId(const string& nm, uint4 i, int4 scope = 0); ///< Construct given a name and id
    const string& getName(void) const {
        return name;
    } ///< Get the attribute's name
    uint4 getId(void) const {
        return id;
    } ///< Get the attribute's id
    bool operator==(const AttributeId& op2) const {
        return (id == op2.id);
    } ///< Test equality with another AttributeId
    static uint4 find(const string& nm, int4 scope); ///< Find the id associated with a specific attribute name
    static void initialize(void);                    ///< Populate a hashtable with all AttributeId objects
    friend bool operator==(uint4 id, const AttributeId& op2) {
        return (id == op2.id);
    } ///< Test equality of a raw integer id with an AttributeId
    friend bool operator==(const AttributeId& op1, uint4 id) {
        return (op1.id == id);
    } ///< Test equality of an AttributeId with a raw integer id
};

/// \brief An annotation for a specific collection of hierarchical data
///
/// This class parallels the XML concept of an \b element.  An ElementId describes a collection of data, where each
/// piece is annotated by a specific AttributeId.  In addition, each ElementId can contain zero or more \e child
/// ElementId objects, forming a hierarchy of annotated data.  Each ElementId has a name, which is unique at least
/// within the context of its parent ElementId. Internally this name is associated with an integer id. A special
/// AttributeId ATTRIB_CONTENT is used to label the XML element's text content, which is traditionally not labeled
/// as an attribute.
class ElementId {
    static unordered_map<string, uint4> lookupElementId; ///< A map of ElementId names to their associated id
    static vector<ElementId*>& getList(void);            ///< Retrieve the list of static ElementId
    string name;                                         ///< The name of the element
    uint4 id;                                            ///< The (internal) id of the attribute
public:
    ElementId(const string& nm, uint4 i, int4 scope = 0); ///< Construct given a name and id
    const string& getName(void) const {
        return name;
    } ///< Get the element's name
    uint4 getId(void) const {
        return id;
    } ///< Get the element's id
    bool operator==(const ElementId& op2) const {
        return (id == op2.id);
    } ///< Test equality with another ElementId
    static uint4 find(const string& nm, int4 scope); ///< Find the id associated with a specific element name
    static void initialize(void);                    ///< Populate a hashtable with all ElementId objects
    friend bool operator==(uint4 id, const ElementId& op2) {
        return (id == op2.id);
    } ///< Test equality of a raw integer id with an ElementId
    friend bool operator==(const ElementId& op1, uint4 id) {
        return (op1.id == id);
    } ///< Test equality of an ElementId with a raw integer id
    friend bool operator!=(uint4 id, const ElementId& op2) {
        return (id != op2.id);
    } ///< Test inequality of a raw integer id with an ElementId
    friend bool operator!=(const ElementId& op1, uint4 id) {
        return (op1.id != id);
    } ///< Test inequality of an ElementId with a raw integer id
};

class AddrSpace;
class AddrSpaceManager;

/// \brief A class for reading structured data from a stream
///
/// All data is loosely structured as with an XML document.  A document contains a nested set
/// of \b elements, with labels corresponding to the ElementId class. A single element can hold
/// zero or more attributes and zero or more child elements.  An attribute holds a primitive
/// data element (bool, integer, string) and is labeled by an AttributeId. The document is traversed
/// using a sequence of openElement() and closeElement() calls, intermixed with read*() calls to extract
/// the data. The elements are traversed in a depth first order.  Attributes within an element can
/// be traversed in order using repeated calls to the getNextAttributeId() method, followed by a calls to
/// one of the read*(void) methods to extract the data.  Alternately a read*(AttributeId) call can be used
/// to extract data for an attribute known to be in the element.  There is a special content attribute
/// whose data can be extracted using a read*(AttributeId) call that is passed the special ATTRIB_CONTENT id.
/// This attribute will not be traversed by getNextAttribute().
class Decoder {
protected:
    const AddrSpaceManager* spcManager; ///< Manager for decoding address space attributes
public:
    Decoder(const AddrSpaceManager* spc) {
        spcManager = spc;
    } ///< Base constructor

    const AddrSpaceManager* getAddrSpaceManager(void) const {
        return spcManager;
    } ///< Get the manager used for address space decoding
    virtual ~Decoder(void) {} ///< Destructor

    /// \brief Prepare to decode a given stream
    ///
    /// Called once before any decoding.  Currently this is assumed to make an internal copy of the stream data,
    /// i.e. the input stream is cleared before any decoding takes place.
    /// \param s is the given input stream to be decode
    /// \return \b true if the stream was fully ingested
    virtual void ingestStream(istream& s) = 0;

    /// \brief Peek at the next child element of the current parent, without traversing in (opening) it.
    ///
    /// The element id is returned, which can be compared to ElementId labels.
    /// If there are no remaining child elements to traverse, 0 is returned.
    /// \return the element id or 0
    virtual uint4 peekElement(void) = 0;

    /// \brief Open (traverse into) the next child element of the current parent.
    ///
    /// The child becomes the current parent.  The list of attributes is initialized for use with
    /// getNextAttributeId.
    /// \return the id of the child element
    virtual uint4 openElement(void) = 0;

    /// \brief Open (traverse into) the next child element, which must be of a specific type
    ///
    /// The child becomes the current parent, and its attributes are initialized for use with getNextAttributeId.
    /// The child must match the given element id or an exception is thrown.
    /// \param elemId is the given element id to match
    /// \return the id of the child element
    virtual uint4 openElement(const ElementId& elemId) = 0;

    /// \brief Close the current element
    ///
    /// The data for the current element is considered fully processed.  If the element has additional children,
    /// an exception is thrown.  The stream must indicate the end of the element in some way.
    /// \param id is the id of the element to close (which must be the current element)
    virtual void closeElement(uint4 id) = 0;

    /// \brief Close the current element, skipping any child elements that have not yet been parsed
    ///
    /// This closes the given element, which must be current.  If there are child elements that have not been
    /// parsed, this is not considered an error, and they are skipped over in the parse.
    /// \param id is the id of the element to close (which must be the current element)
    virtual void closeElementSkipping(uint4 id) = 0;

    /// \brief Get the next attribute id for the current element
    ///
    /// Attributes are automatically set up for traversal using this method, when the element is opened.
    /// If all attributes have been traversed (or there are no attributes), 0 is returned.
    /// \return the id of the next attribute or 0
    virtual uint4 getNextAttributeId(void) = 0;

    /// \brief Get the id for the (current) attribute, assuming it is indexed
    ///
    /// Assuming the previous call to getNextAttributeId() returned the id of ATTRIB_UNKNOWN,
    /// reinterpret the attribute as being an indexed form of the given attribute. If the attribute
    /// matches, return this indexed id, otherwise return ATTRIB_UNKNOWN.
    /// \param attribId is the attribute being indexed
    /// \return the indexed id or ATTRIB_UNKNOWN
    virtual uint4 getIndexedAttributeId(const AttributeId& attribId) = 0;

    /// \brief Reset attribute traversal for the current element
    ///
    /// Attributes for a single element can be traversed more than once using the getNextAttributeId method.
    virtual void rewindAttributes(void) = 0;

    /// \brief Parse the current attribute as a boolean value
    ///
    /// The last attribute, as returned by getNextAttributeId, is treated as a boolean, and its value is returned.
    /// \return the boolean value associated with the current attribute.
    virtual bool readBool(void) = 0;

    /// \brief Find and parse a specific attribute in the current element as a boolean value
    ///
    /// The set of attributes for the current element is searched for a match to the given attribute id.
    /// This attribute is then parsed as a boolean and its value returned.
    /// If there is no attribute matching the id, an exception is thrown.
    /// Parsing via getNextAttributeId is reset.
    /// \param attribId is the specific attribute id to match
    /// \return the boolean value
    virtual bool readBool(const AttributeId& attribId) = 0;

    /// \brief Parse the current attribute as a signed integer value
    ///
    /// The last attribute, as returned by getNextAttributeId, is treated as a signed integer, and its value is
    /// returned.
    /// \return the signed integer value associated with the current attribute.
    virtual intb readSignedInteger(void) = 0;

    /// \brief Find and parse a specific attribute in the current element as a signed integer
    ///
    /// The set of attributes for the current element is searched for a match to the given attribute id.
    /// This attribute is then parsed as a signed integer and its value returned.
    /// If there is no attribute matching the id, an exception is thrown.
    /// Parsing via getNextAttributeId is reset.
    /// \param attribId is the specific attribute id to match
    /// \return the signed integer value
    virtual intb readSignedInteger(const AttributeId& attribId) = 0;

    /// \brief Parse the current attribute as either a signed integer value or a string.
    ///
    /// If the attribute is an integer, its value is returned. If the attribute is a string, it must match an
    /// expected string passed to the method, and a predetermined integer value associated with the string is
    /// returned. If the attribute neither matches the expected string nor is an integer, the return value is
    /// undefined.
    /// \param expect is the string value to expect if the attribute is encoded as a string
    /// \param expectval is the integer value to return if the attribute matches the expected string
    /// \return the encoded integer or the integer value associated with the expected string
    virtual intb readSignedIntegerExpectString(const string& expect, intb expectval) = 0;

    /// \brief Find and parse a specific attribute in the current element as either a signed integer or a string.
    ///
    /// If the attribute is an integer, its value is parsed and returned.
    /// If the attribute is encoded as a string, it must match an expected string passed to this method.
    /// In this case, a predetermined integer value is passed back, indicating a matching string was parsed.
    /// If the attribute neither matches the expected string nor is an integer, the return value is undefined.
    /// If there is no attribute matching the id, an exception is thrown.
    /// \param attribId is the specific attribute id to match
    /// \param expect is the string to expect, if the attribute is not encoded as an integer
    /// \param expectval is the integer value to return if the attribute matches the expected string
    /// \return the encoded integer or the integer value associated with the expected string
    virtual intb readSignedIntegerExpectString(const AttributeId& attribId, const string& expect, intb expectval) = 0;

    /// \brief Parse the current attribute as an unsigned integer value
    ///
    /// The last attribute, as returned by getNextAttributeId, is treated as an unsigned integer, and its value is
    /// returned.
    /// \return the unsigned integer value associated with the current attribute.
    virtual uintb readUnsignedInteger(void) = 0;

    /// \brief Find and parse a specific attribute in the current element as an unsigned integer
    ///
    /// The set of attributes for the current element is searched for a match to the given attribute id.
    /// This attribute is then parsed as an unsigned integer and its value returned.
    /// If there is no attribute matching the id, an exception is thrown.
    /// Parsing via getNextAttributeId is reset.
    /// \param attribId is the specific attribute id to match
    /// \return the unsigned integer value
    virtual uintb readUnsignedInteger(const AttributeId& attribId) = 0;

    /// \brief Parse the current attribute as a string
    ///
    /// The last attribute, as returned by getNextAttributeId, is returned as a string.
    /// \return the string associated with the current attribute.
    virtual string readString(void) = 0;

    /// \brief Find the specific attribute in the current element and return it as a string
    ///
    /// The set of attributes for the current element is searched for a match to the given attribute id.
    /// This attribute is then returned as a string.  If there is no attribute matching the id, and exception is
    /// thrown. Parse via getNextAttributeId is reset.
    /// \param attribId is the specific attribute id to match
    /// \return the string associated with the attribute
    virtual string readString(const AttributeId& attribId) = 0;

    /// \brief Parse the current attribute as an address space
    ///
    /// The last attribute, as returned by getNextAttributeId, is returned as an address space.
    /// \return the address space associated with the current attribute.
    virtual AddrSpace* readSpace(void) = 0;

    /// \brief Find the specific attribute in the current element and return it as an address space
    ///
    /// Search attributes from the current element for a match to the given attribute id.
    /// Return this attribute as an address space. If there is no attribute matching the id, an exception is thrown.
    /// Parse via getNextAttributeId is reset.
    /// \param attribId is the specific attribute id to match
    /// \return the address space associated with the attribute
    virtual AddrSpace* readSpace(const AttributeId& attribId) = 0;

    /// \brief Parse the current attribute as a p-code OpCode
    ///
    /// The last attribute, as returned by getNextAttributeId, is returned as an OpCode.
    /// \return the OpCode associated with the current attribute
    virtual OpCode readOpcode(void) = 0;

    /// \brief Find the specific attribute in the current element and return it as an OpCode
    ///
    /// Search attributes from the current element for a match to the given attribute id.
    /// Return this attribute as an OpCode. If there is no matching attribute id, an exception is thrown.
    /// Parse via getNextAttributeId is reset.
    /// \param attribId is the specific attribute id to match
    /// \return the OpCode associated with the attribute
    virtual OpCode readOpcode(AttributeId& attribId) = 0;

    /// \brief Skip parsing of the next element
    ///
    /// The element skipped is the one that would be opened by the next call to openElement.
    void skipElement(void) {
        uint4 elemId = openElement();
        closeElementSkipping(elemId);
    }
};

/// \brief A class for writing structured data to a stream
///
/// The resulting encoded data is structured similarly to an XML document. The document contains a nested set
/// of \b elements, with labels corresponding to the ElementId class. A single element can hold
/// zero or more attributes and zero or more child elements.  An \b attribute holds a primitive
/// data element (bool, integer, string) and is labeled by an AttributeId. The document is written
/// using a sequence of openElement() and closeElement() calls, intermixed with write*() calls to encode
/// the data primitives.  All primitives written using a write*() call are associated with current open element,
/// and all write*() calls for one element must come before opening any child element.
/// The traditional XML element text content can be written using the special ATTRIB_CONTENT AttributeId, which
/// must be the last write*() call associated with the specific element.
class Encoder {
public:
    virtual ~Encoder(void) {} ///< Destructor

    /// \brief Begin a new element in the encoding
    ///
    /// The element will have the given ElementId annotation and becomes the \e current element.
    /// \param elemId is the given ElementId annotation
    virtual void openElement(const ElementId& elemId) = 0;

    /// \brief End the current element in the encoding
    ///
    /// The current element must match the given annotation or an exception is thrown.
    /// \param elemId is the given (expected) annotation for the current element
    virtual void closeElement(const ElementId& elemId) = 0;

    /// \brief Write an annotated boolean value into the encoding
    ///
    /// The boolean data is associated with the given AttributeId annotation and the current open element.
    /// \param attribId is the given AttributeId annotation
    /// \param val is boolean value to encode
    virtual void writeBool(const AttributeId& attribId, bool val) = 0;

    /// \brief Write an annotated signed integer value into the encoding
    ///
    /// The integer is associated with the given AttributeId annotation and the current open element.
    /// \param attribId is the given AttributeId annotation
    /// \param val is the signed integer value to encode
    virtual void writeSignedInteger(const AttributeId& attribId, intb val) = 0;

    /// \brief Write an annotated unsigned integer value into the encoding
    ///
    /// The integer is associated with the given AttributeId annotation and the current open element.
    /// \param attribId is the given AttributeId annotation
    /// \param val is the unsigned integer value to encode
    virtual void writeUnsignedInteger(const AttributeId& attribId, uintb val) = 0;

    /// \brief Write an annotated string into the encoding
    ///
    /// The string is associated with the given AttributeId annotation and the current open element.
    /// \param attribId is the given AttributeId annotation
    /// \param val is the string to encode
    virtual void writeString(const AttributeId& attribId, const string& val) = 0;

    /// \brief Write an annotated string, using an indexed attribute, into the encoding
    ///
    /// Multiple attributes with a shared name can be written to the same element by calling this method
    /// multiple times with a different \b index value. The encoding will use attribute ids up to the base id
    /// plus the maximum index passed in.  Implementors must be careful to not use other attributes with ids
    /// bigger than the base id within the element taking the indexed attribute.
    /// \param attribId is the shared AttributeId
    /// \param index is the unique index to associated with the string
    /// \param val is the string to encode
    virtual void writeStringIndexed(const AttributeId& attribId, uint4 index, const string& val) = 0;

    /// \brief Write an address space reference into the encoding
    ///
    /// The address space is associated with the given AttributeId annotation and the current open element.
    /// \param attribId is the given AttributeId annotation
    /// \param spc is the address space to encode
    virtual void writeSpace(const AttributeId& attribId, const AddrSpace* spc) = 0;

    /// \brief Write a p-code operation opcode into the encoding, associating it with the given annotation
    ///
    /// \param attribId is the given annotation
    /// \param opc is the opcode
    virtual void writeOpcode(const AttributeId& attribId, OpCode opc) = 0;
};

/// \brief An XML based decoder
///
/// The underlying transfer encoding is an XML document.  The decoder can either be initialized with an
/// existing Element as the root of the data to transfer, or the ingestStream() method can be invoked
/// to read the XML document from an input stream, in which case the decoder manages the Document object.
class XmlDecode : public Decoder {
    Document* document;                     ///< An ingested XML document, owned by \b this decoder
    const Element* rootElement;             ///< The root XML element to be decoded
    vector<const Element*> elStack;         ///< Stack of currently \e open elements
    vector<List::const_iterator> iterStack; ///< Index of next child for each \e open element
    int4 attributeIndex;                    ///< Position of \e current attribute to parse (in \e current element)
    int4 scope;                             ///< Scope of element/attribute tags to look up
    int4 findMatchingAttribute(const Element* el, const string& attribName);

public:
    XmlDecode(const AddrSpaceManager* spc, const Element* root, int4 sc = 0) : Decoder(spc) {
        document = (Document*)0;
        rootElement = root;
        attributeIndex = -1;
        scope = sc;
    } ///< Constructor with preparsed root
    XmlDecode(const AddrSpaceManager* spc, int4 sc = 0) : Decoder(spc) {
        document = (Document*)0;
        rootElement = (const Element*)0;
        attributeIndex = -1;
        scope = sc;
    } ///< Constructor for use with ingestStream
    const Element* getCurrentXmlElement(void) const {
        return elStack.back();
    } ///< Get pointer to underlying XML element object
    virtual ~XmlDecode(void);
    virtual void ingestStream(istream& s);
    virtual uint4 peekElement(void);
    virtual uint4 openElement(void);
    virtual uint4 openElement(const ElementId& elemId);
    virtual void closeElement(uint4 id);
    virtual void closeElementSkipping(uint4 id);
    virtual void rewindAttributes(void);
    virtual uint4 getNextAttributeId(void);
    virtual uint4 getIndexedAttributeId(const AttributeId& attribId);
    virtual bool readBool(void);
    virtual bool readBool(const AttributeId& attribId);
    virtual intb readSignedInteger(void);
    virtual intb readSignedInteger(const AttributeId& attribId);
    virtual intb readSignedIntegerExpectString(const string& expect, intb expectval);
    virtual intb readSignedIntegerExpectString(const AttributeId& attribId, const string& expect, intb expectval);
    virtual uintb readUnsignedInteger(void);
    virtual uintb readUnsignedInteger(const AttributeId& attribId);
    virtual string readString(void);
    virtual string readString(const AttributeId& attribId);
    virtual AddrSpace* readSpace(void);
    virtual AddrSpace* readSpace(const AttributeId& attribId);
    virtual OpCode readOpcode(void);
    virtual OpCode readOpcode(AttributeId& attribId);
};

/// \brief An XML based encoder
///
/// The underlying transfer encoding is an XML document.  The encoder is initialized with a stream which will
/// receive the XML document as calls are made on the encoder.
class XmlEncode : public Encoder {
    friend class XmlDecode;
    enum {
        tag_start = 0,   ///< Tag has been opened, attributes can be written
        tag_content = 1, ///< Opening tag and content have been written
        tag_stop = 2     ///< No tag is currently being written
    };
    static const char spaces[];   ///< Array of ' ' characters for emitting indents
    static const int4 MAX_SPACES; ///< Maximum number of leading spaces when indenting XML
    ostream& outStream;           ///< The stream receiving the encoded data
    int4 tagStatus;               ///< Stage of writing an element tag
    int4 depth;                   ///< Depth of open elements
    bool doFormatting;            ///< \b true if encoder should indent and emit newlines
    void newLine(void);           ///< Emit a newline and proper indenting for the next tag
public:
    XmlEncode(ostream& s, bool doFormat = true) : outStream(s) {
        depth = 0;
        tagStatus = tag_stop;
        doFormatting = doFormat;
    } ///< Construct from a stream
    virtual void openElement(const ElementId& elemId);
    virtual void closeElement(const ElementId& elemId);
    virtual void writeBool(const AttributeId& attribId, bool val);
    virtual void writeSignedInteger(const AttributeId& attribId, intb val);
    virtual void writeUnsignedInteger(const AttributeId& attribId, uintb val);
    virtual void writeString(const AttributeId& attribId, const string& val);
    virtual void writeStringIndexed(const AttributeId& attribId, uint4 index, const string& val);
    virtual void writeSpace(const AttributeId& attribId, const AddrSpace* spc);
    virtual void writeOpcode(const AttributeId& attribId, OpCode opc);
};

/// \brief Protocol format for PackedEncode and PackedDecode classes
///
/// All bytes in the encoding are expected to be non-zero.  Element encoding looks like
///   - 01xiiiii is an element start
///   - 10xiiiii is an element end
///   - 11xiiiii is an attribute start
///
/// Where iiiii is the (first) 5 bits of the element/attribute id.
/// If x=0, the id is complete.  If x=1, the next byte contains 7 more bits of the id:  1iiiiiii
///
/// After an attribute start, there follows a \e type byte:  ttttllll, where the first 4 bits indicate the
/// type of attribute and final 4 bits are a \b length \b code.  The types are:
///   - 1 = boolean (lengthcode=0 for false, lengthcode=1 for true)
///   - 2 = positive signed integer
///   - 3 = negative signed integer (stored in negated form)
///   - 4 = unsigned integer
///   - 5 = basic address space (encoded as the integer index of the space)
///   - 6 = special address space (lengthcode 0=>stack 1=>join 2=>fspec 3=>iop)
///   - 7 = string
///
/// All attribute types except \e boolean and \e special, have an encoded integer after the \e type byte.
/// The \b length \b code, indicates the number bytes used to encode the integer, 7-bits of info per byte, 1iiiiiii.
/// A \b length \b code of zero is used to encode an integer value of 0, with no following bytes.
///
/// For strings, the integer encoded after the \e type byte, is the actual length of the string.  The
/// string data itself is stored immediately after the length integer using UTF8 format.
namespace PackedFormat {
inline constexpr uint1 HEADER_MASK = 0xc0;              ///< Bits encoding the record type
inline constexpr uint1 ELEMENT_START = 0x40;            ///< Header for an element start record
inline constexpr uint1 ELEMENT_END = 0x80;              ///< Header for an element end record
inline constexpr uint1 ATTRIBUTE = 0xc0;                ///< Header for an attribute record
inline constexpr uint1 HEADEREXTEND_MASK = 0x20;        ///< Bit indicating the id extends into the next byte
inline constexpr uint1 ELEMENTID_MASK = 0x1f;           ///< Bits encoding (part of) the id in the record header
inline constexpr uint1 RAWDATA_MASK = 0x7f;             ///< Bits of raw data in follow-on bytes
inline constexpr int4 RAWDATA_BITSPERBYTE = 7;          ///< Number of bits used in a follow-on byte
inline constexpr uint1 RAWDATA_MARKER = 0x80;           ///< The unused bit in follow-on bytes. (Always set to 1)
inline constexpr int4 TYPECODE_SHIFT = 4;               ///< Bit position of the type code in the type byte
inline constexpr uint1 LENGTHCODE_MASK = 0xf;           ///< Bits in the type byte forming the length code
inline constexpr uint1 TYPECODE_BOOLEAN = 1;            ///< Type code for the \e boolean type
inline constexpr uint1 TYPECODE_SIGNEDINT_POSITIVE = 2; ///< Type code for the \e signed \e positive \e integer type
inline constexpr uint1 TYPECODE_SIGNEDINT_NEGATIVE = 3; ///< Type code for the \e signed \e negative \e integer type
inline constexpr uint1 TYPECODE_UNSIGNEDINT = 4;        ///< Type code for the \e unsigned \e integer type
inline constexpr uint1 TYPECODE_ADDRESSSPACE = 5;       ///< Type code for the \e address \e space type
inline constexpr uint1 TYPECODE_SPECIALSPACE = 6;       ///< Type code for the \e special \e address \e space type
inline constexpr uint1 TYPECODE_STRING = 7;             ///< Type code for the \e string type
inline constexpr uint4 SPECIALSPACE_STACK = 0;          ///< Special code for the \e stack space
inline constexpr uint4 SPECIALSPACE_JOIN = 1;           ///< Special code for the \e join space
inline constexpr uint4 SPECIALSPACE_FSPEC = 2;          ///< Special code for the \e fspec space
inline constexpr uint4 SPECIALSPACE_IOP = 3;            ///< Special code for the \e iop space
inline constexpr uint4 SPECIALSPACE_SPACEBASE = 4;      ///< Special code for a \e spacebase space
} // namespace PackedFormat

/// \brief A byte-based decoder designed to marshal info to the decompiler efficiently
///
/// The decoder expects an encoding as described in PackedFormat.  When ingested, the stream bytes are
/// held in a sequence of arrays (ByteChunk). During decoding, \b this object maintains a Position in the
/// stream at the start and end of the current open element, and a Position of the next attribute to read to
/// facilitate getNextAttributeId() and associated read*() methods.
class PackedDecode : public Decoder {
public:
    static const int4 BUFFER_SIZE; ///< The size, in bytes, of a single cached chunk of the input stream
private:
    /// \brief A bounded array of bytes
    class ByteChunk {
        friend class PackedDecode;
        uint1* start; ///< Start of the byte array
        uint1* end;   ///< End of the byte array
    public:
        ByteChunk(uint1* s, uint1* e) {
            start = s;
            end = e;
        } ///< Constructor
    };
    /// \brief An iterator into input stream
    class Position {
        friend class PackedDecode;
        list<ByteChunk>::const_iterator seqIter; ///< Current byte sequence
        uint1* current;                          ///< Current position in sequence
        uint1* end;                              ///< End of current sequence
    };
    list<ByteChunk> inStream; ///< Incoming raw data as a sequence of byte arrays
    Position startPos;        ///< Position at the start of the current open element
    Position curPos;          ///< Position of the next attribute as returned by getNextAttributeId
    Position endPos;          ///< Ending position after all attributes in current open element
    bool attributeRead;       ///< Has the last attribute returned by getNextAttributeId been read
    uint1 getByte(Position& pos) {
        return *pos.current;
    } ///< Get the byte at the current position, do not advance
    uint1 getBytePlus1(Position& pos); ///< Get the byte following the current byte, do not advance position
    uint1 getNextByte(Position& pos);  ///< Get the byte at the current position and advance to the next byte
    void advancePosition(Position& pos, uint4 skip); ///< Advance the position by the given number of bytes
    uint8 readInteger(int4 len); ///< Read an integer from the \e current position given its length in bytes
    uint4 readLengthCode(uint1 typeByte) {
        return ((uint4)typeByte & PackedFormat::LENGTHCODE_MASK);
    } ///< Extract length code from type byte
    void findMatchingAttribute(const AttributeId& attribId); ///< Find attribute matching the given id in open element
    void skipAttribute(void);                                ///< Skip over the attribute at the current position
    void skipAttributeRemaining(uint1 typeByte);             ///< Skip over remaining attribute data, after a mismatch
protected:
    uint1* allocateNextInputBuffer(int4 pad); ///< Allocate the next chunk of space in the input stream
    void endIngest(int4 bufPos);              ///< Finish set up for reading input stream
public:
    PackedDecode(const AddrSpaceManager* spcManager) : Decoder(spcManager) {} ///< Constructor
    virtual ~PackedDecode(void);
    virtual void ingestStream(istream& s);
    virtual uint4 peekElement(void);
    virtual uint4 openElement(void);
    virtual uint4 openElement(const ElementId& elemId);
    virtual void closeElement(uint4 id);
    virtual void closeElementSkipping(uint4 id);
    virtual void rewindAttributes(void);
    virtual uint4 getNextAttributeId(void);
    virtual uint4 getIndexedAttributeId(const AttributeId& attribId);
    virtual bool readBool(void);
    virtual bool readBool(const AttributeId& attribId);
    virtual intb readSignedInteger(void);
    virtual intb readSignedInteger(const AttributeId& attribId);
    virtual intb readSignedIntegerExpectString(const string& expect, intb expectval);
    virtual intb readSignedIntegerExpectString(const AttributeId& attribId, const string& expect, intb expectval);
    virtual uintb readUnsignedInteger(void);
    virtual uintb readUnsignedInteger(const AttributeId& attribId);
    virtual string readString(void);
    virtual string readString(const AttributeId& attribId);
    virtual AddrSpace* readSpace(void);
    virtual AddrSpace* readSpace(const AttributeId& attribId);
    virtual OpCode readOpcode(void);
    virtual OpCode readOpcode(AttributeId& attribId);
};

/// \brief A byte-based encoder designed to marshal from the decompiler efficiently
///
/// See PackedDecode for details of the encoding format.
class PackedEncode : public Encoder {
    ostream& outStream;                           ///< The stream receiving the encoded data
    void writeHeader(uint1 header, uint4 id);     ///< Write a header, element or attribute, to stream
    void writeInteger(uint1 typeByte, uint8 val); ///< Write an integer value to the stream
public:
    PackedEncode(ostream& s) : outStream(s) {} ///< Construct from a stream
    virtual void openElement(const ElementId& elemId);
    virtual void closeElement(const ElementId& elemId);
    virtual void writeBool(const AttributeId& attribId, bool val);
    virtual void writeSignedInteger(const AttributeId& attribId, intb val);
    virtual void writeUnsignedInteger(const AttributeId& attribId, uintb val);
    virtual void writeString(const AttributeId& attribId, const string& val);
    virtual void writeStringIndexed(const AttributeId& attribId, uint4 index, const string& val);
    virtual void writeSpace(const AttributeId& attribId, const AddrSpace* spc);
    virtual void writeOpcode(const AttributeId& attribId, OpCode opc);
};

/// An exception is thrown if the position currently points to the last byte in the stream
/// \param pos is the position in the stream to look ahead from
/// \return the next byte
inline uint1 PackedDecode::getBytePlus1(Position& pos)

{
    uint1* ptr = pos.current + 1;
    if (ptr == pos.end) {
        list<ByteChunk>::const_iterator iter = pos.seqIter;
        ++iter;
        if (iter == inStream.end())
            throw DecoderError("Unexpected end of stream");
        ptr = (*iter).start;
    }
    return *ptr;
}

/// An exception is thrown if there are no additional bytes in the stream
/// \param pos is the position of the byte
/// \return the byte at the current position
inline uint1 PackedDecode::getNextByte(Position& pos)

{
    uint1 res = *pos.current;
    pos.current += 1;
    if (pos.current != pos.end)
        return res;
    ++pos.seqIter;
    if (pos.seqIter == inStream.end())
        throw DecoderError("Unexpected end of stream");
    pos.current = (*pos.seqIter).start;
    pos.end = (*pos.seqIter).end;
    return res;
}

/// An exception is thrown of position is advanced past the end of the stream
/// \param pos is the position being advanced
/// \param skip is the number of bytes to advance
inline void PackedDecode::advancePosition(Position& pos, uint4 skip)

{
    while (pos.end - pos.current <= skip) {
        skip -= (pos.end - pos.current);
        ++pos.seqIter;
        if (pos.seqIter == inStream.end())
            throw DecoderError("Unexpected end of stream");
        pos.current = (*pos.seqIter).start;
        pos.end = (*pos.seqIter).end;
    }
    pos.current += skip;
}

/// Allocate an array of BUFFER_SIZE bytes and add it to the in-memory stream
/// \param pad is the number of bytes of padding to add to the allocation size, above BUFFER_SIZE
/// \return the newly allocated buffer
inline uint1* PackedDecode::allocateNextInputBuffer(int4 pad)

{
    uint1* buf = new uint1[BUFFER_SIZE + pad];
    inStream.emplace_back(buf, buf + BUFFER_SIZE);
    return buf;
}

/// \param header is the type of header
/// \param id is the id associated with the element or attribute
inline void PackedEncode::writeHeader(uint1 header, uint4 id)

{
    if (id > 0x1f) {
        header |= PackedFormat::HEADEREXTEND_MASK;
        header |= (id >> PackedFormat::RAWDATA_BITSPERBYTE);
        uint1 extendByte = (id & PackedFormat::RAWDATA_MASK) | PackedFormat::RAWDATA_MARKER;
        outStream.put(header);
        outStream.put(extendByte);
    } else {
        header |= id;
        outStream.put(header);
    }
}

extern ElementId ELEM_UNKNOWN;     ///< Special element to represent an element with an unrecognized name
extern AttributeId ATTRIB_UNKNOWN; ///< Special attribute  to represent an attribute with an unrecognized name
extern AttributeId ATTRIB_CONTENT; ///< Special attribute for XML text content of an element

/// The name is looked up in the scoped list of attributes.  If the attribute is not in the list, a special
/// placeholder attribute, ATTRIB_UNKNOWN, is returned as a placeholder for attributes with unrecognized names.
/// \param nm is the name of the attribute
/// \param scope is the id of the scope in which to lookup of the name
/// \return the associated id
inline uint4 AttributeId::find(const string& nm, int4 scope)

{
    if (scope == 0) { // Current only support reverse look up for scope 0
        unordered_map<string, uint4>::const_iterator iter = lookupAttributeId.find(nm);
        if (iter != lookupAttributeId.end())
            return (*iter).second;
    }
    return ATTRIB_UNKNOWN.id;
}

/// The name is looked up in the scoped list of elements.  If the element is not in the list, a special
/// placeholder element, ELEM_UNKNOWN, is returned as a placeholder for elements with unrecognized names.
/// \param nm is the name of the element
/// \param scope is the id of the scope in which to search
/// \return the associated id
inline uint4 ElementId::find(const string& nm, int4 scope)

{
    if (scope == 0) {
        unordered_map<string, uint4>::const_iterator iter = lookupElementId.find(nm);
        if (iter != lookupElementId.end())
            return (*iter).second;
    }
    return ELEM_UNKNOWN.id;
}

extern AttributeId ATTRIB_ALIGN;           ///< Marshaling attribute "align"
extern AttributeId ATTRIB_BIGENDIAN;       ///< Marshaling attribute "bigendian"
extern AttributeId ATTRIB_CONSTRUCTOR;     ///< Marshaling attribute "constructor"
extern AttributeId ATTRIB_DESTRUCTOR;      ///< Marshaling attribute "destructor"
extern AttributeId ATTRIB_EXTRAPOP;        ///< Marshaling attribute "extrapop"
extern AttributeId ATTRIB_FORMAT;          ///< Marshaling attribute "format"
extern AttributeId ATTRIB_HIDDENRETPARM;   ///< Marshaling attribute "hiddenretparm"
extern AttributeId ATTRIB_ID;              ///< Marshaling attribute "id"
extern AttributeId ATTRIB_INDEX;           ///< Marshaling attribute "index"
extern AttributeId ATTRIB_INDIRECTSTORAGE; ///< Marshaling attribute "indirectstorage"
extern AttributeId ATTRIB_METATYPE;        ///< Marshaling attribute "metatype"
extern AttributeId ATTRIB_MODEL;           ///< Marshaling attribute "model"
extern AttributeId ATTRIB_NAME;            ///< Marshaling attribute "name"
extern AttributeId ATTRIB_NAMELOCK;        ///< Marshaling attribute "namelock"
extern AttributeId ATTRIB_OFFSET;          ///< Marshaling attribute "offset"
extern AttributeId ATTRIB_READONLY;        ///< Marshaling attribute "readonly"
extern AttributeId ATTRIB_REF;             ///< Marshaling attribute "ref"
extern AttributeId ATTRIB_SIZE;            ///< Marshaling attribute "size"
extern AttributeId ATTRIB_SPACE;           ///< Marshaling attribute "space"
extern AttributeId ATTRIB_THISPTR;         ///< Marshaling attribute "thisptr"
extern AttributeId ATTRIB_TYPE;            ///< Marshaling attribute "type"
extern AttributeId ATTRIB_TYPELOCK;        ///< Marshaling attribute "typelock"
extern AttributeId ATTRIB_VAL;             ///< Marshaling attribute "val"
extern AttributeId ATTRIB_VALUE;           ///< Marshaling attribute "value"
extern AttributeId ATTRIB_WORDSIZE;        ///< Marshaling attribute "wordsize"
extern AttributeId ATTRIB_STORAGE;         ///< Marshaling attribute "storage"
extern AttributeId ATTRIB_STACKSPILL;      ///< Marshaling attribute "stackspill"

extern ElementId ELEM_DATA;          ///< Marshaling element \<data>
extern ElementId ELEM_INPUT;         ///< Marshaling element \<input>
extern ElementId ELEM_OFF;           ///< Marshaling element \<off>
extern ElementId ELEM_OUTPUT;        ///< Marshaling element \<output>
extern ElementId ELEM_RETURNADDRESS; ///< Marshaling element \<returnaddress>
extern ElementId ELEM_SYMBOL;        ///< Marshaling element \<symbol>
extern ElementId ELEM_TARGET;        ///< Marshaling element \<target>
extern ElementId ELEM_VAL;           ///< Marshaling element \<val>
extern ElementId ELEM_VALUE;         ///< Marshaling element \<value>
extern ElementId ELEM_VOID;          ///< Marshaling element \<void>

#endif

} // namespace ghidra

namespace ghidra {
// Implementation bodies co-located from: capability.cppm

// Port provenance: mechanically copied from Ghidra/Features/Decompiler/src/decompile/cpp/capability.cc.
// The implementation is preserved from the original native decompiler source.
/* ###
 * IP: GHIDRA
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

/// Access static vector of CapabilityPoint objects that are registered during static initialization
/// The list itself is created once on the first call to this method
/// \e after all the static initializers have run
/// \return the list of registered extensions
vector<CapabilityPoint*>& CapabilityPoint::getList(void)

{
    static vector<CapabilityPoint*> thelist; // This gets allocated exactly once on first call
    return thelist;
}

/// Constructing the object automatically registers it.
/// For global instances, this happens during static initialization
CapabilityPoint::CapabilityPoint(void)

{
    getList().push_back(this);
}

/// Give all registered capabilities a chance to initialize (\e after all static initialization has happened)
void CapabilityPoint::initializeAll(void)

{
    vector<CapabilityPoint*>& list(getList());
    for (int4 i = 0; i < list.size(); ++i) {
        CapabilityPoint* ptr = list[i];
        ptr->initialize();
    }
    list.clear();
}

} // namespace ghidra

namespace ghidra {
// Implementation bodies co-located from: xml.cppm

// Port provenance: the public DOM and SAX-compatible API is preserved from
// Ghidra/Features/Decompiler/src/decompile/cpp/xml.cc.
// The generated parser is replaced by a pugixml-backed implementation while
// retaining the original ghidra Element/Document/DocumentStorage behavior.
/* ###
 * IP: GHIDRA
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

string Attributes::bogus_uri("http://unused.uri");

namespace {

/// Uses pugixml while disabling its XML line-ending and attribute-value
/// normalization, both of which differ from the original generated scanner.
const unsigned int XML_PARSE_OPTIONS = (pugi::parse_default & ~(pugi::parse_wconv_attribute | pugi::parse_eol)) |
                                       pugi::parse_ws_pcdata | pugi::parse_comments | pugi::parse_declaration |
                                       pugi::parse_pi | pugi::parse_doctype;

/// Stores one source-level entity replaced before pugixml parsing so that its
/// result can retain the original parser's single-byte conversion semantics.
struct LegacyReference {
    string marker;
    char value;
};

/// Returns whether a string begins with the supplied literal at the given byte
/// offset without interpreting or normalizing any source bytes.
bool startsWith(const string& source, uint4 offset, const char* literal) {
    const string needle(literal);
    return offset <= source.size() && source.size() - offset >= needle.size() &&
           source.compare(offset, needle.size(), needle) == 0;
}

/// Creates a marker absent from the original source and records its byte value.
string makeReferenceMarker(const string& source, vector<LegacyReference>& references, char value) {
    uint4 index = static_cast<uint4>(references.size());
    string marker;
    do {
        marker = "__ghidra_xml_reference_" + std::to_string(index++) + "__";
    } while (source.find(marker) != string::npos);
    references.push_back(LegacyReference{marker, value});
    return marker;
}

/// Converts the original parser's numeric character reference accumulator to
/// its final byte. The generated parser appended an int4 to std::string,
/// which converted the accumulated value to one char instead of UTF-8.
char legacyNumericValue(const string& digits, bool hexadecimal) {
    unsigned int value = 0;
    const unsigned int radix = hexadecimal ? 16U : 10U;
    for (char digit : digits) {
        unsigned int part;
        if (digit >= '0' && digit <= '9')
            part = static_cast<unsigned int>(digit - '0');
        else if (digit >= 'A' && digit <= 'F')
            part = 10U + static_cast<unsigned int>(digit - 'A');
        else
            part = 10U + static_cast<unsigned int>(digit - 'a');
        value = value * radix + part;
    }
    return static_cast<char>(value & 0xffU);
}

/// Replaces the five named entities and numeric references recognized by the
/// original parser, retaining its 0xff fallback for unknown named entities.
/// Comments and CDATA remain byte-for-byte intact.
string preserveLegacyReferences(const string& source, vector<LegacyReference>& references) {
    string result;
    result.reserve(source.size());
    for (uint4 index = 0; index < source.size();) {
        if (startsWith(source, index, "<!--")) {
            const string::size_type end = source.find("-->", index + 4);
            const string::size_type limit = end == string::npos ? source.size() : end + 3;
            result.append(source, index, limit - index);
            index = static_cast<uint4>(limit);
            continue;
        }
        if (startsWith(source, index, "<![CDATA[")) {
            const string::size_type end = source.find("]]>", index + 9);
            const string::size_type limit = end == string::npos ? source.size() : end + 3;
            result.append(source, index, limit - index);
            index = static_cast<uint4>(limit);
            continue;
        }
        if (source[index] == '&') {
            uint4 cursor = index + 1;
            bool hexadecimal = false;
            if (cursor < source.size() && source[cursor] == '#') {
                ++cursor;
                if (cursor < source.size() && source[cursor] == 'x') {
                    hexadecimal = true;
                    ++cursor;
                }
                const uint4 digitsStart = cursor;
                while (cursor < source.size()) {
                    const char digit = source[cursor];
                    const bool valid = hexadecimal ? ((digit >= '0' && digit <= '9') ||
                                                      (digit >= 'A' && digit <= 'F') || (digit >= 'a' && digit <= 'f'))
                                                   : (digit >= '0' && digit <= '9');
                    if (!valid)
                        break;
                    ++cursor;
                }
                if (cursor > digitsStart && cursor < source.size() && source[cursor] == ';') {
                    const string digits = source.substr(digitsStart, cursor - digitsStart);
                    result += makeReferenceMarker(source, references, legacyNumericValue(digits, hexadecimal));
                    index = cursor + 1;
                    continue;
                }
            } else if (cursor < source.size() && ((source[cursor] >= 'A' && source[cursor] <= 'Z') ||
                                                  (source[cursor] >= 'a' && source[cursor] <= 'z'))) {
                const uint4 nameStart = cursor++;
                while (cursor < source.size()) {
                    const char nameChar = source[cursor];
                    if (!((nameChar >= 'A' && nameChar <= 'Z') || (nameChar >= 'a' && nameChar <= 'z') ||
                          (nameChar >= '0' && nameChar <= '9') || nameChar == '.' || nameChar == '-' ||
                          nameChar == '_' || nameChar == ':'))
                        break;
                    ++cursor;
                }
                if (cursor < source.size() && source[cursor] == ';') {
                    const string name = source.substr(nameStart, cursor - nameStart);
                    char value = 0;
                    if (name == "lt")
                        value = '<';
                    else if (name == "amp")
                        value = '&';
                    else if (name == "gt")
                        value = '>';
                    else if (name == "quot")
                        value = '"';
                    else if (name == "apos")
                        value = '\'';
                    else
                        value = static_cast<char>(-1);
                    result += makeReferenceMarker(source, references, value);
                    index = cursor + 1;
                    continue;
                }
            }
        }
        result += source[index++];
    }
    return result;
}

/// Restores source-level entity bytes in an attribute or text value returned
/// by pugixml. Markers are guaranteed not to collide with the original input.
string restoreLegacyReferences(const char* value, const vector<LegacyReference>& references) {
    string result(value == nullptr ? "" : value);
    for (const LegacyReference& reference : references) {
        for (string::size_type position = result.find(reference.marker); position != string::npos;
             position = result.find(reference.marker, position + 1)) {
            result.replace(position, reference.marker.size(), 1, reference.value);
        }
    }
    return result;
}

/// Finds the first unsupported processing instruction or DTD in source order,
/// including malformed constructs that pugixml might diagnose too early.
string findUnsupportedMarkup(const string& source) {
    for (uint4 index = 0; index < source.size(); ++index) {
        if (!startsWith(source, index, "<"))
            continue;
        if (startsWith(source, index, "<!--")) {
            const string::size_type end = source.find("-->", index + 4);
            if (end == string::npos)
                return "";
            index = static_cast<uint4>(end + 2);
        } else if (startsWith(source, index, "<![CDATA[")) {
            const string::size_type end = source.find("]]>", index + 9);
            if (end == string::npos)
                return "";
            index = static_cast<uint4>(end + 2);
        } else if (startsWith(source, index, "<!DOCTYPE")) {
            return "DTD's not supported";
        } else if (startsWith(source, index, "<?") && !startsWith(source, index, "<?xml")) {
            return "Processing instructions are not supported";
        }
    }
    return "";
}

/// Reports a pugixml parse failure using the diagnostic format exposed by the
/// existing ContentHandler error callback.
void reportParseError(ContentHandler* handler, const pugi::xml_parse_result& result) {
    string message("XML parse error");
    if (result.description() != nullptr && result.description()[0] != '\0') {
        message += ": ";
        message += result.description();
    }
    message += " at byte offset ";
    message += std::to_string(result.offset);
    handler->setError(message);
}

/// Reports a structural XML error that pugixml accepts for an empty document.
void reportStructuralError(ContentHandler* handler, const string& message) {
    handler->setError(message);
}

/// Returns true when text consists only of the four whitespace characters
/// classified as ignorable by the original generated parser.
bool isIgnorableWhitespace(const string& text) {
    for (char cur : text) {
        if (cur != ' ' && cur != '\n' && cur != '\r' && cur != '\t')
            return false;
    }
    return true;
}

/// Replays one text node through the same character/ignorable-whitespace split
/// used by the original XML scanner.
void emitText(ContentHandler* handler, const char* text) {
    if (text == nullptr || *text == '\0')
        return;
    const string value(text);
    const int4 length = static_cast<int4>(value.size());
    if (isIgnorableWhitespace(value))
        handler->ignorableWhitespace(text, 0, length);
    else
        handler->characters(text, 0, length);
}

/// Replays an XML declaration in the order used by the original grammar.
void emitDeclaration(const pugi::xml_node& node, ContentHandler* handler, const vector<LegacyReference>& references) {
    const pugi::xml_attribute version = node.attribute("version");
    if (version)
        handler->setVersion(restoreLegacyReferences(version.value(), references));

    const pugi::xml_attribute encoding = node.attribute("encoding");
    if (encoding)
        handler->setEncoding(restoreLegacyReferences(encoding.value(), references));
}

/// Returns the first unsupported node in a parsed DOM using document order.
string findUnsupportedNode(const pugi::xml_node& node) {
    for (pugi::xml_node child = node.first_child(); child; child = child.next_sibling()) {
        if (child.type() == pugi::node_doctype)
            return "DTD's not supported";
        if (child.type() == pugi::node_pi)
            return "Processing instructions are not supported";
        const string nested = findUnsupportedNode(child);
        if (!nested.empty())
            return nested;
    }
    return "";
}

/// Emits one already-restored text segment using the original whitespace split.
void emitTextSegment(ContentHandler* handler, const string& text) {
    if (text.empty())
        return;
    const int4 length = static_cast<int4>(text.size());
    if (isIgnorableWhitespace(text))
        handler->ignorableWhitespace(text.data(), 0, length);
    else
        handler->characters(text.data(), 0, length);
}

/// Replays text while retaining event boundaries at source-level references.
void emitText(ContentHandler* handler, const char* text, const vector<LegacyReference>& references) {
    const string raw(text == nullptr ? "" : text);
    string::size_type position = 0;
    while (position < raw.size()) {
        string::size_type next = string::npos;
        const LegacyReference* matched = nullptr;
        for (const LegacyReference& reference : references) {
            const string::size_type candidate = raw.find(reference.marker, position);
            if (candidate != string::npos && (next == string::npos || candidate < next)) {
                next = candidate;
                matched = &reference;
            }
        }
        if (next == string::npos) {
            emitTextSegment(handler, restoreLegacyReferences(raw.substr(position).c_str(), references));
            break;
        }
        emitTextSegment(handler, restoreLegacyReferences(raw.substr(position, next - position).c_str(), references));
        emitTextSegment(handler, string(1, matched->value));
        position = next + matched->marker.size();
    }
}

/// Replays a pugixml DOM node through the legacy SAX-compatible callbacks.
void emitNode(const pugi::xml_node& node, ContentHandler* handler, const vector<LegacyReference>& references) {
    switch (node.type()) {
        case pugi::node_element: {
            Attributes attributes(new string(node.name()));
            for (pugi::xml_attribute attribute = node.first_attribute(); attribute;
                 attribute = attribute.next_attribute()) {
                attributes.add_attribute(new string(attribute.name()),
                                         new string(restoreLegacyReferences(attribute.value(), references)));
            }

            const string& name = attributes.getelemName();
            const string& uri = attributes.getelemURI();
            handler->startElement(uri, name, name, attributes);
            for (pugi::xml_node child = node.first_child(); child; child = child.next_sibling())
                emitNode(child, handler, references);
            handler->endElement(uri, name, name);
            break;
        }
        case pugi::node_pcdata:
        case pugi::node_cdata:
            emitText(handler, node.value(), references);
            break;
        case pugi::node_declaration:
            emitDeclaration(node, handler, references);
            break;
        case pugi::node_comment:
        case pugi::node_pi:
        case pugi::node_doctype:
        case pugi::node_null:
        case pugi::node_document:
            // Comments are intentionally ignored after parsing; processing
            // instructions and DTDs are rejected before this replay phase.
            break;
    }
}

/// Replays all top-level nodes after the XML document has been validated.
void emitDocument(const pugi::xml_document& document, ContentHandler* handler,
                  const vector<LegacyReference>& references) {
    for (pugi::xml_node node = document.first_child(); node; node = node.next_sibling())
        emitNode(node, handler, references);
}

/// Counts document element nodes so an empty parsed stream cannot produce the
/// undefined getRoot() result permitted by the legacy empty Document object.
int4 countDocumentElements(const pugi::xml_document& document) {
    int4 count = 0;
    for (pugi::xml_node node = document.first_child(); node; node = node.next_sibling()) {
        if (node.type() == pugi::node_element)
            ++count;
    }
    return count;
}

} // namespace

/// Adds a newly opened element to the DOM and copies its attributes.
void TreeHandler::startElement(const string& namespaceURI, const string& localName, const string& qualifiedName,
                               const Attributes& atts) {
    (void)namespaceURI;
    (void)qualifiedName;
    Element* newel = new Element(cur);
    cur->addChild(newel);
    cur = newel;
    newel->setName(localName);
    for (int4 i = 0; i < atts.getLength(); ++i)
        newel->addAttribute(atts.getLocalName(i), atts.getValue(i));
}

/// Moves the tree-building cursor back to the parent of the closed element.
void TreeHandler::endElement(const string& namespaceURI, const string& localName, const string& qualifiedName) {
    (void)namespaceURI;
    (void)localName;
    (void)qualifiedName;
    cur = cur->getParent();
}

/// Appends parsed character data to the current DOM element.
void TreeHandler::characters(const char* text, int4 start, int4 length) {
    cur->addContent(text, start, length);
}

/// Recursively destroys all child elements owned by this element.
Element::~Element(void) {
    for (List::iterator iter = children.begin(); iter != children.end(); ++iter)
        delete *iter;
}

/// Finds an attribute by name and preserves the original missing-attribute
/// exception contract.
const string& Element::getAttributeValue(const string& nm) const {
    for (uint4 i = 0; i < attr.size(); ++i) {
        if (attr[i] == nm)
            return value[i];
    }
    throw DecoderError("Unknown attribute: " + nm);
}

/// Releases every document owned by this storage object.
DocumentStorage::~DocumentStorage(void) {
    for (int4 i = 0; i < doclist.size(); ++i) {
        if (doclist[i] != (Document*)0)
            delete doclist[i];
    }
}

/// Parses and retains one XML document in this storage object's ownership list.
Document* DocumentStorage::parseDocument(istream& s) {
    doclist.push_back((Document*)0);
    doclist.back() = xml_tree(s);
    return doclist.back();
}

/// Opens, parses, and retains an XML document from the local filesystem.
Document* DocumentStorage::openDocument(const string& filename) {
    ifstream s(filename.c_str());
    if (!s)
        throw DecoderError("Unable to open xml document " + filename);
    Document* res = parseDocument(s);
    s.close();
    return res;
}

/// Registers an element under its tag name, replacing an existing registration.
void DocumentStorage::registerTag(const Element* el) {
    tagmap[el->getName()] = el;
}

/// Looks up a previously registered element by tag name.
const Element* DocumentStorage::getTag(const string& nm) const {
    map<string, const Element*>::const_iterator iter = tagmap.find(nm);
    if (iter != tagmap.end())
        return (*iter).second;
    return (const Element*)0;
}

/// Parses an XML stream with pugixml and replays the legacy ContentHandler
/// callbacks without exposing pugixml types to the decompiler engine.
int4 xml_parse(istream& i, ContentHandler* hand, int4 dbg) {
    (void)dbg;
    if (hand == (ContentHandler*)0)
        return 1;

    hand->startDocument();

    ostringstream sourceStream;
    sourceStream << i.rdbuf();
    const string source = sourceStream.str();
    const string sourceDiagnostic = findUnsupportedMarkup(source);
    if (!sourceDiagnostic.empty()) {
        reportStructuralError(hand, sourceDiagnostic);
        return 1;
    }

    vector<LegacyReference> references;
    const string parserInput = preserveLegacyReferences(source, references);
    istringstream parserStream(parserInput);
    pugi::xml_document document;
    const pugi::xml_parse_result result = document.load(parserStream, XML_PARSE_OPTIONS);
    if (!result) {
        reportParseError(hand, result);
        return static_cast<int4>(result.status);
    }

    const string parsedDiagnostic = findUnsupportedNode(document);
    if (!parsedDiagnostic.empty()) {
        reportStructuralError(hand, parsedDiagnostic);
        return 1;
    }
    if (countDocumentElements(document) != 1) {
        reportStructuralError(hand, "XML document must contain exactly one root element");
        return 1;
    }

    emitDocument(document, hand, references);
    hand->endDocument();
    return 0;
}

/// Builds an owned Element DOM by routing the stream through TreeHandler.
Document* xml_tree(istream& i) {
    Document* doc = new Document();
    TreeHandler handle(doc);
    if (0 != xml_parse(i, &handle)) {
        delete doc;
        throw DecoderError(handle.getError());
    }
    return doc;
}

/// Escapes the five XML characters used by the original stream encoder.
void xml_escape(ostream& s, const char* str) {
    if (str == (const char*)0)
        return;
    while (*str != '\0') {
        if (*str < '?') {
            if (*str == '<')
                s << "&lt;";
            else if (*str == '>')
                s << "&gt;";
            else if (*str == '&')
                s << "&amp;";
            else if (*str == '"')
                s << "&quot;";
            else if (*str == '\'')
                s << "&apos;";
            else
                s << *str;
        } else
            s << *str;
        ++str;
    }
}

} // namespace ghidra
