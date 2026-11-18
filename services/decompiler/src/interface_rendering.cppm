// Native decompiler rendering interface declarations and implementations.
export module recode.decompiler:rendering;
import std;
import :foundation;
import :serialization;
import :address;
import :pcode;
import :memory;
import :datatypes;

export namespace ghidra {
// Converted declaration source: comment_interface.cppm

export class FlowBlock;
class PcodeOp;
class Funcdata;

extern ElementId ELEM_COMMENT;   ///< Marshaling element \<comment>
extern ElementId ELEM_COMMENTDB; ///< Marshaling element \<commentdb>
extern ElementId ELEM_TEXT;      ///< Marshaling element \<text>

/// \brief A comment attached to a specific function and code address
///
/// Things contains the actual character data of the comment. It is
/// fundamentally attached to a specific function and to the address of
/// an instruction (within the function's body). Comments
/// can be categorized as a \e header (or not) depending on whether
/// it should be displayed as part of the general description of the
/// function or not. Other properties can be assigned to a comment, to
/// allow the user to specify the subset of all comments they want to display.
class Comment {
    friend class CommentDatabaseInternal;
    uint4 type;           ///< The properties associated with the comment
    int4 uniq;            ///< Sub-identifier for uniqueness
    Address funcaddr;     ///< Address of the function containing the comment
    Address addr;         ///< Address associated with the comment
    string text;          ///< The body of the comment
    mutable bool emitted; ///< \b true if this comment has already been emitted
public:
    /// \brief Possible properties associated with a comment
    enum comment_type {
        user1 = 1,         ///< The first user defined property
        user2 = 2,         ///< The second user defined property
        user3 = 4,         ///< The third user defined property
        header = 8,        ///< The comment should be displayed in the function header
        warning = 16,      ///< The comment is auto-generated to alert the user
        warningheader = 32 ///< The comment is auto-generated and should be in the header
    };
    Comment(uint4 tp, const Address& fad, const Address& ad, int4 uq, const string& txt); ///< Constructor
    Comment(void) {} ///< Constructor for use with decode
    void setEmitted(bool val) const {
        emitted = val;
    } ///< Mark that \b this comment has been emitted
    bool isEmitted(void) const {
        return emitted;
    } ///< Return \b true if \b this comment is already emitted
    uint4 getType(void) const {
        return type;
    } ///< Get the properties associated with the comment
    const Address& getFuncAddr(void) const {
        return funcaddr;
    } ///< Get the address of the function containing the comment
    const Address& getAddr(void) const {
        return addr;
    } ///< Get the address to which the instruction is attached
    int4 getUniq(void) const {
        return uniq;
    } ///< Get the sub-sorting index
    const string& getText(void) const {
        return text;
    } ///< Get the body of the comment
    void encode(Encoder& encoder) const;                ///< Encode the comment to a stream
    void decode(Decoder& decoder);                      ///< Decode the comment from a stream
    static uint4 encodeCommentType(const string& name); ///< Convert name string to comment property
    static string decodeCommentType(uint4 val);         ///< Convert comment property to string
};

/// \brief Compare two Comment pointers
///
/// Comments are ordered first by function, then address,
/// then the sub-sort index.
struct CommentOrder {
    bool operator()(const Comment* a, const Comment* b) const; ///< Comparison operator
};

typedef set<Comment*, CommentOrder> CommentSet; ///< A set of comments sorted by function and address

/// \brief An interface to a container of comments
///
/// Comments can be added (and removed) from a database, keying
/// on the function and address the Comment is attached to.
/// The interface can generate a \e begin and \e end iterator covering
/// all Comment objects for a single function.
class CommentDatabase {
public:
    CommentDatabase(void) {}          ///< Constructor
    virtual ~CommentDatabase(void) {} ///< Destructor
    virtual void clear(void) = 0;     ///< Clear all comments from this container

    /// \brief Clear all comments matching (one of) the indicated types
    ///
    /// Clearing is restricted to comments belonging to a specific function and matching
    /// at least one of the given properties
    /// \param fad is the address of the owning function
    /// \param tp is a set of one or more properties
    virtual void clearType(const Address& fad, uint4 tp) = 0;

    /// \brief Add a new comment to the container
    ///
    /// \param tp is a set of properties to associate with the new comment (may be zero)
    /// \param fad is the address of the function to which the comment belongs
    /// \param ad is the address to which the comment is attached
    /// \param txt is the body of the comment
    virtual void addComment(uint4 tp, const Address& fad, const Address& ad, const string& txt) = 0;

    /// \brief Add a new comment to the container, making sure there is no duplicate
    ///
    /// If there is already a comment at the same address with the same body, no
    /// new comment is added.
    /// \param tp is a set of properties to associate with the new comment (may be zero)
    /// \param fad is the address of the function to which the comment belongs
    /// \param ad is the address to which the comment is attached
    /// \param txt is the body of the comment
    /// \return \b true if a new Comment was created, \b false if there was a duplicate
    virtual bool addCommentNoDuplicate(uint4 tp, const Address& fad, const Address& ad, const string& txt) = 0;

    /// \brief Remove the given Comment object from the container
    ///
    /// \param com is the given Comment
    virtual void deleteComment(Comment* com) = 0;

    /// \brief Get an iterator to the beginning of comments for a single function
    ///
    /// \param fad is the address of the function
    /// \return the beginning iterator
    virtual CommentSet::const_iterator beginComment(const Address& fad) const = 0;

    /// \brief Get an iterator to the ending of comments for a single function
    ///
    /// \param fad is the address of the function
    /// \return the ending iterator
    virtual CommentSet::const_iterator endComment(const Address& fad) const = 0;

    /// \brief Encode all comments in the container to a stream
    ///
    /// Writes a \<commentdb> element, with \<comment> children for each Comment object.
    /// \param encoder is the stream encoder
    virtual void encode(Encoder& encoder) const = 0;

    /// \brief Decode all comments from a \<commentdb> element
    ///
    /// \param decoder is the stream decoder
    virtual void decode(Decoder& decoder) = 0;
};

/// \brief An in-memory implementation of the CommentDatabase API
///
/// All Comment objects are held in memory in a sorted container.  This
/// can be used as stand-alone database of comments, or it can act as a
/// cache for some other container.
class CommentDatabaseInternal : public CommentDatabase {
    CommentSet commentset; ///< The sorted set of Comment objects
public:
    CommentDatabaseInternal(void); ///< Constructor
    virtual ~CommentDatabaseInternal(void);
    virtual void clear(void);
    virtual void clearType(const Address& fad, uint4 tp);
    virtual void addComment(uint4 tp, const Address& fad, const Address& ad, const string& txt);
    virtual bool addCommentNoDuplicate(uint4 tp, const Address& fad, const Address& ad, const string& txt);
    virtual void deleteComment(Comment* com);
    virtual CommentSet::const_iterator beginComment(const Address& fad) const;
    virtual CommentSet::const_iterator endComment(const Address& fad) const;
    virtual void encode(Encoder& encoder) const;
    virtual void decode(Decoder& decoder);
};

/// \brief A class for sorting comments into and within basic blocks
///
/// The decompiler endeavors to display comments within the flow of the
/// source code statements it generates. Comments should be placed at or near
/// the statement that encompasses the address of the original instruction
/// to which the comment is attached. This is complicated by the fact that
/// instructions may get removed and transformed during decompilation and even whole
/// basic blocks may get removed.
///
/// This class sorts comments into the basic block that contains
/// it. As statements are emitted, comments can get picked up, in the correct order,
/// even if there is no longer a specific p-code operation at the comment's address.
/// The decompiler maintains information about basic blocks that have been entirely
/// removed, in which case, the user can elect to not display the corresponding comments.
///
/// This class also acts as state for walking comments within a specific basic block or
/// within the header.
class CommentSorter {
public:
    enum {
        header_basic = 0,   ///< Basic header comments
        header_unplaced = 1 ///< Comment that can't be placed in code flow
    };

private:
    /// \brief The sorting key for placing a Comment within a specific basic block
    struct Subsort {
        int4 index;  ///< Either the basic block index or -1 for a function header
        uint4 order; ///< The order index within the basic block
        uint4 pos;   ///< A final count to guarantee a unique sorting

        /// \brief Compare comments based on basic block, then position within the block
        ///
        /// \param op2 is the other key to compare with \b this
        /// \return \b true if \b this gets ordered before the other key
        bool operator<(const Subsort& op2) const {
            if (index == op2.index) {
                if (order == op2.order)
                    return (pos < op2.pos);
                return (order < op2.order);
            }
            return (index < op2.index);
        }

        /// \brief Initialize a key for a header comment
        ///
        /// \param headerType can be either \b header_basic or \b header_unplaced
        void setHeader(uint4 headerType) {
            index = -1; // -1 indicates a header comment
            order = headerType;
        }

        /// \brief Initialize a key for a basic block position
        ///
        /// \param i is the index of the basic block
        /// \param ord is the position within the block
        void setBlock(int4 i, uint4 ord) {
            index = i;
            order = ord;
        }
    };
    map<Subsort, Comment*> commmap;                       ///< Comments for the current function, sorted by block
    mutable map<Subsort, Comment*>::const_iterator start; ///< Iterator to current comment being walked
    map<Subsort, Comment*>::const_iterator stop;          ///< Last comment in current set being walked
    map<Subsort, Comment*>::const_iterator opstop;        ///< Statement landmark within current set of comments
    bool displayUnplacedComments; ///< True if unplaced comments should be displayed (in the header)
    bool findPosition(Subsort& subsort, Comment* comm, const Funcdata* fd); ///< Establish sorting key for a Comment
public:
    CommentSorter(void) {
        displayUnplacedComments = false;
    } ///< Constructor
    void setupFunctionList(uint4 tp, const Funcdata* fd, const CommentDatabase& db, bool displayUnplaced);
    void setupBlockList(const FlowBlock* bl); ///< Prepare to walk comments from a single basic block
    void setupOpList(const PcodeOp* op);      ///< Establish a p-code landmark within the current set of comments
    void setupHeader(uint4 headerType);       ///< Prepare to walk comments in the header
    bool hasNext(void) const {
        return (start != opstop);
    } ///< Return \b true if there are more comments to emit in the current set
    Comment* getNext(void) const {
        Comment* res = (*start).second;
        ++start;
        return res;
    } ///< Advance to the next comment
};

// Converted declaration source: prettyprint_interface.cppm

class Varnode;
class PcodeOp;
export class FlowBlock;
class Funcdata;
class Symbol;
class PendPrint;

extern AttributeId ATTRIB_BLOCKREF;   ///< Marshaling attribute "blockref"
extern AttributeId ATTRIB_CLOSE;      ///< Marshaling attribute "close"
extern AttributeId ATTRIB_COLOR;      ///< Marshaling attribute "color"
extern AttributeId ATTRIB_INDENT;     ///< Marshaling attribute "indent"
extern AttributeId ATTRIB_OFF;        ///< Marshaling attribute "off"
extern AttributeId ATTRIB_OPEN;       ///< Marshaling attribute "open"
extern AttributeId ATTRIB_OPREF;      ///< Marshaling attribute "opref"
extern AttributeId ATTRIB_VARREF;     ///< Marshaling attribute "varref"
extern ElementId ELEM_BREAK;          ///< Marshaling element \<break>
extern ElementId ELEM_CLANG_DOCUMENT; ///< Marshaling element \<clang_document>
extern ElementId ELEM_FUNCNAME;       ///< Marshaling element \<funcname>
extern ElementId ELEM_FUNCPROTO;      ///< Marshaling element \<funcproto>
extern ElementId ELEM_LABEL;          ///< Marshaling element \<label>
extern ElementId ELEM_RETURN_TYPE;    ///< Marshaling element \<return_type>
extern ElementId ELEM_STATEMENT;      ///< Marshaling element \<statement>
extern ElementId ELEM_SYNTAX;         ///< Marshaling element \<syntax>
extern ElementId ELEM_VARDECL;        ///< Marshaling element \<vardecl>
extern ElementId ELEM_VARIABLE;       ///< Marshaling element \<variable>

/// \brief Interface for emitting the Decompiler's formal output: source code
///
/// There are two basic functions being implemented through this interface:
///
/// \b Markup: allows recording of the natural grouping of the high-level tokens
/// and directly links the nodes of the abstract syntax tree to the emitted tokens.
///
/// \b Pretty \b printing: Line breaks and additional white space characters are
/// inserted within the emitted source code to enforce a maximum number of characters
/// per line while minimizing breaks in important groups of syntax.
/// Where extra line breaks are necessary, additional indenting is provided to
/// reduce the impact on readability.
///
/// All printing must be surrounded by at least one \e begin and \e end tag pair:
///   - beginDocument endDocument surrounds a whole document of code output
///   - beginFunction endFunction surrounds a whole declaration and body of a function
///   - beginBlock endBlock surrounds control-flow elements
///   - beginReturnType endReturnType
///   - beginVarDecl endVarDecl surrounds variable declarations
///   - beginStatement endStatement  surrounds a single statement
///   - beginFuncProto endFuncProto  surrounds a function prototype declaration
///
/// Additional printing groups can be specified with tag pairs:
///   - openParen closeParen creates a unit surrounded by parentheses and treats
///   - openGroup closeGroup create an arbitrary printing unit
///   - startIndent stopIndent prints a unit at a given indent level
///   - startComment stopComment delimit comments for special indenting and filling
///
/// The tag* functions, emit the actual language tokens, supplying appropriate markup.
///   - tagVariable to print variables
///   - tagOp to print operators
///   - tagFuncName to print a function identifiers
///   - tagType to print data-type identifiers
///   - tagField to print field identifiers for structured data-types
///   - tagComment to print words in a comment
///   - tagLabel to print control-flow labels
///
///   - print is used for any other syntax
///   - spaces is used to print whitespace
///   - tagLine forces a line break
///   - tagLine(indent) forces a line break with an indent override
///
/// For an implementation that actually does pretty printing, see EmitPrettyPrint.
class Emit {
public:
    static const string EMPTY_STRING; ///< An empty string
protected:
    int4 indentlevel;     ///< Current indent level (in fixed width characters)
    int4 parenlevel;      ///< Current depth of parentheses
    int4 indentincrement; ///< Change in indentlevel per level of nesting
    PendPrint* pendPrint; ///< Pending print callback
    void resetDefaultsInternal(void) {
        indentincrement = 2;
    } ///< Set options to default values for EmitMarkup
    void emitPending(void); ///< Emit any pending print commands
public:
    Emit(void) {
        indentlevel = 0;
        parenlevel = 0;
        pendPrint = (PendPrint*)0;
        resetDefaultsInternal();
    } ///< Constructor
    /// \brief Possible types of syntax highlighting
    ///
    /// Values must match constants in ClangToken
    enum syntax_highlight {
        keyword_color = 0,  ///< Keyword in the high-level language
        comment_color = 1,  ///< Comments
        type_color = 2,     ///< Data-type identifiers
        funcname_color = 3, ///< Function identifiers
        var_color = 4,      ///< Local variable identifiers
        const_color = 5,    ///< Constant values
        param_color = 6,    ///< Function parameters
        global_color = 7,   ///< Global variable identifiers
        no_color = 8,       ///< Un-highlighted
        error_color = 9,    ///< Indicates a warning or error state
        special_color = 10  ///< A token with special/highlighted meaning
    };

    /// \brief Different brace formatting styles
    enum brace_style {
        same_line = 0, ///< Opening brace on the same line as if/do/while/for/switch
        next_line = 1, ///< Opening brace is on next line
        skip_line = 2  ///< Opening brace is two lines down
    };
    virtual ~Emit(void) {} ///< Destructor

    /// \brief Begin a whole document of output
    ///
    /// Inform the emitter that generation of the source code document has begun
    /// \return an id associated with the document
    virtual int4 beginDocument(void) = 0;

    /// \brief End a whole document of output
    ///
    /// Inform the emitter that generation of the source code document is finished
    /// \param id is the id associated with the document (as returned by beginDocument)
    virtual void endDocument(int4 id) = 0;

    /// \brief Begin a whole declaration and body of a function
    ///
    /// Inform the emitter that generation of a function body has begun
    /// \return an id associated with the function body
    virtual int4 beginFunction(const Funcdata* fd) = 0;

    /// \brief End a whole declaration and body of a function
    ///
    /// Inform the emitter that generation of a function body has ended
    /// \param id is the id associated with the function body (as returned by beginFunction)
    virtual void endFunction(int4 id) = 0;

    /// \brief Begin a control-flow element
    ///
    /// Inform the emitter that a new control-flow section is starting. This is a source code unit
    /// usually surrounded with curly braces '{' and '}'.
    /// \param bl is the block structure object associated with the section
    /// \return an id associated with the section
    virtual int4 beginBlock(const FlowBlock* bl) = 0;

    /// \brief End a control-flow element
    ///
    /// Inform the emitter that a control-flow section is ending.
    /// \param id is the id associated with the section (as returned by beginBlock)
    virtual void endBlock(int4 id) = 0;

    /// \brief Force a line break
    ///
    /// Tell the emitter that a new line is desired at the current indent level
    virtual void tagLine(void) = 0;

    /// \brief Force a line break and indent level
    ///
    /// Tell the emitter that a new line is desired at a specific indent level. The indent level
    /// is overridden only for the line, then it returns to its previous value.
    /// \param indent is the desired indent level for the new line
    virtual void tagLine(int4 indent) = 0;

    /// \brief Begin a return type declaration
    ///
    /// Inform the emitter that generation of a function's return type is starting.
    /// \param vn (if non-null) is the storage location for the return value
    /// \return an id associated with the return type
    virtual int4 beginReturnType(const Varnode* vn) = 0;

    /// \brief End a return type declaration
    ///
    /// Inform the emitter that generation of a function's return type is ending.
    /// \param id is the id associated with the return type (as returned by beginReturnType)
    virtual void endReturnType(int4 id) = 0;

    /// \brief Begin a variable declaration
    ///
    /// Inform the emitter that a variable declaration has started.
    /// \param sym is the symbol being declared
    /// \return an id associated with the declaration
    virtual int4 beginVarDecl(const Symbol* sym) = 0;

    /// \brief End a variable declaration
    ///
    /// Inform the emitter that a variable declaration has ended.
    /// \param id is the id associated with the declaration (as returned by beginVarDecl)
    virtual void endVarDecl(int4 id) = 0;

    /// \brief Begin a source code statement
    ///
    /// Inform the emitter that a source code statement is beginning.
    /// \param op is the root p-code operation of the statement
    /// \return an id associated with the statement
    virtual int4 beginStatement(const PcodeOp* op) = 0;

    /// \brief End a source code statement
    ///
    /// Inform the emitter that a source code statement is ending.
    /// \param id is the id associated with the statement (as returned by beginStatement)
    virtual void endStatement(int4 id) = 0;

    /// \brief Begin a function prototype declaration
    ///
    /// Inform the emitter that a function prototype is starting.
    /// \return an id associated with the prototype
    virtual int4 beginFuncProto(void) = 0;

    /// \brief End a function prototype declaration
    ///
    /// Inform the emitter that a function prototype is ending.
    /// \param id is the id associated with the prototype (as returned by beginFuncProto)
    virtual void endFuncProto(int4 id) = 0;

    /// \brief Emit a variable token
    ///
    /// An identifier string representing the variable is output, possibly with additional markup.
    /// \param name is the character data for the identifier
    /// \param hl indicates how the identifier should be highlighted
    /// \param vn is the Varnode representing the variable within the syntax tree
    /// \param op is a p-code operation related to the use of the variable (may be null)
    virtual void tagVariable(const string& name, syntax_highlight hl, const Varnode* vn, const PcodeOp* op) = 0;

    /// \brief Emit an operation token
    ///
    /// The string representing the operation as appropriate for the source language is emitted,
    /// possibly with additional markup.
    /// \param name is the character data for the emitted representation
    /// \param hl indicates how the token should be highlighted
    /// \param op is the PcodeOp object associated with the operation with the syntax tree
    virtual void tagOp(const string& name, syntax_highlight hl, const PcodeOp* op) = 0;

    /// \brief Emit a function identifier
    ///
    /// An identifier string representing the symbol name of the function is emitted, possible
    /// with additional markup.
    /// \param name is the character data for the identifier
    /// \param hl indicates how the identifier should be highlighted
    /// \param fd is the function
    /// \param op is the CALL operation associated within the syntax tree or null for a declaration
    virtual void tagFuncName(const string& name, syntax_highlight hl, const Funcdata* fd, const PcodeOp* op) = 0;

    /// \brief Emit a data-type identifier
    ///
    /// A string representing the name of a data-type, as appropriate for the source language
    /// is emitted, possibly with additional markup.
    /// \param name is the character data for the identifier
    /// \param hl indicates how the identifier should be highlighted
    /// \param ct is the data-type description object
    virtual void tagType(const string& name, syntax_highlight hl, const Datatype* ct) = 0;

    /// \brief Emit an identifier for a field within a structured data-type
    ///
    /// A string representing an individual component of a structured data-type is emitted,
    /// possibly with additional markup.
    /// \param name is the character data for the identifier
    /// \param hl indicates how the identifier should be highlighted
    /// \param ct is the structured data-type containing the field
    /// \param off is the (byte) offset of the field within its structured data-type
    /// \param op is the PcodeOp associated with the field (usually PTRSUB or SUBPIECE)
    virtual void tagField(const string& name, syntax_highlight hl, const Datatype* ct, int4 off, const PcodeOp* op) = 0;

    /// \brief Emit an identifier for a bitfield within a structured data-type
    ///
    /// A string representing an individual component of a structured data-type is emitted,
    /// possibly with additional markup.
    /// \param name is the character data for the identifier
    /// \param hl indicates how the identifier should be highlighted
    /// \param ct is the structured data-type containing the field
    /// \param id is an identifier for the field within its structured data-type
    /// \param op is the PcodeOp associated with the field (usually PTRSUB or SUBPIECE)
    virtual void tagBitField(const string& name, syntax_highlight hl, const Datatype* ct, int4 id,
                             const PcodeOp* op) = 0;

    /// \brief Emit a comment string as part of the generated source code
    ///
    /// Individual comments can be broken up and emitted using multiple calls to this method,
    /// but ultimately the comment delimiters and the body of the comment are both emitted with
    /// this method, which may provide addition markup.
    /// \param name is the character data for the comment
    /// \param hl indicates how the comment should be highlighted
    /// \param spc is the address space of the address where the comment is attached
    /// \param off is the offset of the address where the comment is attached
    virtual void tagComment(const string& name, syntax_highlight hl, const AddrSpace* spc, uintb off) = 0;

    /// \brief Emit a code label identifier
    ///
    /// A string describing a control-flow destination, as appropriate for the source language
    /// is output, possibly with additional markup.
    /// \param name is the character data of the label
    /// \param hl indicates how the label should be highlighted
    /// \param spc is the address space of the code address being labeled
    /// \param off is the offset of the code address being labeled
    virtual void tagLabel(const string& name, syntax_highlight hl, const AddrSpace* spc, uintb off) = 0;

    /// \brief Emit a \e case label constant
    ///
    /// A string describing the \e switch variable value and starting PcodeOp of the \e case block.
    /// \param name is the character data of the value
    /// \param hl indicates how the value should be highlighted
    /// \param op is the first PcodeOp in the \e case block
    /// \param value is the raw integer value underlying the switch value
    virtual void tagCaseLabel(const string& name, syntax_highlight hl, const PcodeOp* op, uintb value) = 0;

    /// \brief Emit other (more unusual) syntax as part of source code generation
    ///
    /// This method is used to emit syntax not covered by the other methods, such as
    /// spaces, semi-colons, braces, and other punctuation.
    /// \param data is the character data of the syntax being emitted
    /// \param hl indicates how the syntax should be highlighted
    virtual void print(const string& data, syntax_highlight hl = no_color) = 0;

    /// \brief Emit an open parenthesis
    ///
    /// This method emits the parenthesis character itself and also starts a printing unit
    /// of the source code being surrounded by the parentheses.
    /// \param paren is the open parenthesis character to emit
    /// \param id is an id to associate with the parenthesis
    /// \return an id associated with the parenthesis
    virtual int4 openParen(const string& paren, int4 id = 0) = 0;

    /// \brief Emit a close parenthesis
    ///
    /// This method emits the parenthesis character itself and ends the printing unit that
    /// was started by the matching open parenthesis.
    /// \param paren is the close parenthesis character to emit
    /// \param id is the id associated with the matching open parenthesis (as returned by openParen)
    virtual void closeParen(const string& paren, int4 id) = 0;

    /// \brief Start a group of things that are printed together
    ///
    /// Inform the emitter that a new printing group is starting.
    /// \return an id associated with the group
    virtual int4 openGroup(void) {
        return 0;
    }

    /// \brief End a group of things that are printed together
    ///
    /// Inform the emitter that a printing group is ending.
    /// \param id is the id associated with the group (as returned by openGroup)
    virtual void closeGroup(int4 id) {}

    /// \brief Reset the emitter to its initial state
    virtual void clear(void) {
        parenlevel = 0;
        indentlevel = 0;
        pendPrint = (PendPrint*)0;
    }
    virtual void setOutputStream(ostream* t) = 0;     ///< Set the output stream for the emitter
    virtual ostream* getOutputStream(void) const = 0; ///< Get the current output stream

    /// \brief Toggle whether \b this emits mark-up or not

    /// If the emitter supports it, \b true turns on mark-up, \b false turns it off. Otherwise there is no effect.
    /// \param val is \b true if markup is desired
    virtual void setMarkup(bool val) {}

    /// \brief Toggle whether \b this emitter produces packed output
    ///
    /// If the emitter supports it, \b true selects packed output and \b false selects unpacked XML output.
    /// Otherwise the method has no effect.
    /// \param val is \b true for packed or \b false for unpacked
    virtual void setPackedOutput(bool val) {}
    virtual void spaces(int4 num, int4 bump = 0);

    /// \brief Start a new indent level
    ///
    /// Inform the emitter that one level of nesting is being added.
    /// \return an id associated with the nesting
    virtual int4 startIndent(void) {
        indentlevel += indentincrement;
        return 0;
    }

    /// \brief End an indent level
    ///
    /// Inform the emitter that the current nesting has ended, and we are returning to the
    /// previous level.
    /// \param id is the id associated with the nesting (as returned by startIndent)
    virtual void stopIndent(int4 id) {
        indentlevel -= indentincrement;
    }

    /// \brief Start a comment block within the emitted source code
    ///
    /// Inform the emitter that a set of comment tokens/lines is starting.
    /// \return an id associated with the comment block
    virtual int4 startComment(void) {
        return 0;
    }

    /// \brief End a comment block
    ///
    /// Inform the emitter that a set of comment tokens/lines is ending.
    /// \param id is the id associated with the block (as returned by startComment)
    virtual void stopComment(int4 id) {}

    /// \brief Flush any remaining character data
    ///
    /// Depending on the particular emitter, tokens and syntax that have been submitted
    /// to the emitter may be held internally for a time before getting output to the
    /// final stream.  This routine makes sure submitted syntax is fully output.
    virtual void flush(void) {}

    /// \brief Provide a maximum line size to the pretty printer
    ///
    /// The emitter may insert line breaks to enforce this maximum.
    /// \param mls is the number of characters to set for the maximum line size
    virtual void setMaxLineSize(int4 mls) {}

    /// \brief Get the current maximum line size
    ///
    /// If the emitter respects a maximum line size, return that size.
    /// \return the maximum line size or -1 if the emitter does not have a maximum
    virtual int4 getMaxLineSize(void) const {
        return -1;
    }

    /// \brief Set the comment fill characters for when line breaks are forced
    ///
    /// If the pretty printer forces a line break in the middle of a comment, this
    /// string is emitted to provide proper syntax and indenting to continue the comment.
    /// \param fill is the set of fill characters
    virtual void setCommentFill(const string& fill) {}

    /// \brief Determine if \b this is an XML markup emitter
    ///
    /// \return \b true if \b this produces an XML markup of its emitted source code
    virtual bool emitsMarkup(void) const = 0;

    /// \brief (Re)set the default emitting options
    virtual void resetDefaults(void) {
        resetDefaultsInternal();
    }

    /// \brief Get the current parentheses depth
    ///
    /// \return the current number of open parenthetical groups
    int4 getParenLevel(void) const {
        return parenlevel;
    }

    /// \brief Get the number of characters indented per level of nesting
    ///
    /// \return the number of characters
    int4 getIndentIncrement(void) const {
        return indentincrement;
    }

    /// \brief Set the number of characters indented per level of nesting
    ///
    /// \param val is the desired number of characters to indent
    void setIndentIncrement(int4 val) {
        indentincrement = val;
    }

    /// \brief Set a pending print callback
    ///
    /// The callback will be issued prior to the next call to tagLine() unless
    /// a the method cancelPendingPrint() is called first.
    /// \param pend is the callback to be issued
    void setPendingPrint(PendPrint* pend) {
        pendPrint = pend;
    }

    /// \brief Cancel any pending print callback
    ///
    /// If there is any print callback pending, cancel it
    void cancelPendingPrint(void) {
        pendPrint = (PendPrint*)0;
    }

    /// \brief Check if the given print callback is still pending
    ///
    /// \param pend is the given print callback to check
    /// \return \b true if the specific print callback is pending
    bool hasPendingPrint(PendPrint* pend) const {
        return (pendPrint == pend);
    }

    /// \brief Emit an opening brace given a specific format and add an indent level
    ///
    /// The brace is emitted on the same line, or on a following line,
    /// depending on the selected style.  One level of indent is added.
    /// \param brace is the string to display as the opening brace
    /// \param style indicates how the brace should be formatted
    /// \return the nesting id associated with the index
    int4 openBraceIndent(const string& brace, brace_style style);

    /// \brief Emit an opening brace given a specific format
    ///
    /// The indent level is \e not increased.  The brace is emitted on the same
    /// line, or on a following line, depending on the selected style.
    /// \param brace is the string to display as the opening brace
    /// \param style indicates how the brace should be formatted
    void openBrace(const string& brace, brace_style style);

    /// \brief Emit a closing brace and remove an indent level
    ///
    /// The brace is emitted on the next line.
    /// \param brace is the string to display as the closing brace
    /// \param id is nesting id of the indent being removed
    void closeBraceIndent(const string& brace, int4 id) {
        stopIndent(id);
        tagLine();
        print(brace);
    }
};

/// \brief Emitter that associates markup with individual tokens
///
/// Variable and operation tokens are associated with their corresponding Varnode or PcodeOp object in
/// the data-flow graph of the decompiled function.
///
/// Explicit descriptions of various token groups is emitted, including:
///  - Function prototypes
///  - Variable declarations
///  - Control-flow blocks
///  - Statements
///
/// Tokens are emitted with syntax highlighting information.
///
/// This class can be used as the low-level back-end to EmitPrettyPrint to provide a solution
/// that does both pretty printing and markup.
class EmitMarkup : public Emit {
protected:
    ostream* s;       ///< Stream being emitted to
    Encoder* encoder; ///< How markup is encoded to the output stream
public:
    EmitMarkup(void) : Emit() {
        s = (ostream*)0;
        encoder = (Encoder*)0;
    } ///< Constructor

    virtual ~EmitMarkup(void);
    virtual int4 beginDocument(void);
    virtual void endDocument(int4 id);
    virtual int4 beginFunction(const Funcdata* fd);
    virtual void endFunction(int4 id);
    virtual int4 beginBlock(const FlowBlock* bl);
    virtual void endBlock(int4 id);
    virtual void tagLine(void);
    virtual void tagLine(int4 indent);
    virtual int4 beginReturnType(const Varnode* vn);
    virtual void endReturnType(int4 id);
    virtual int4 beginVarDecl(const Symbol* sym);
    virtual void endVarDecl(int4 id);
    virtual int4 beginStatement(const PcodeOp* op);
    virtual void endStatement(int4 id);
    virtual int4 beginFuncProto(void);
    virtual void endFuncProto(int4 id);
    virtual void tagVariable(const string& name, syntax_highlight hl, const Varnode* vn, const PcodeOp* op);
    virtual void tagOp(const string& name, syntax_highlight hl, const PcodeOp* op);
    virtual void tagFuncName(const string& name, syntax_highlight hl, const Funcdata* fd, const PcodeOp* op);
    virtual void tagType(const string& name, syntax_highlight hl, const Datatype* ct);
    virtual void tagField(const string& name, syntax_highlight hl, const Datatype* ct, int4 off, const PcodeOp* op);
    virtual void tagBitField(const string& name, syntax_highlight hl, const Datatype* ct, int4 id, const PcodeOp* op);
    virtual void tagComment(const string& name, syntax_highlight hl, const AddrSpace* spc, uintb off);
    virtual void tagLabel(const string& name, syntax_highlight hl, const AddrSpace* spc, uintb off);
    virtual void tagCaseLabel(const string& name, syntax_highlight hl, const PcodeOp* op, uintb value);
    virtual void print(const string& data, syntax_highlight hl = no_color);
    virtual int4 openParen(const string& paren, int4 id = 0);
    virtual void closeParen(const string& paren, int4 id);
    virtual void setOutputStream(ostream* t);
    virtual ostream* getOutputStream(void) const {
        return s;
    }
    virtual void setPackedOutput(bool val);
    virtual bool emitsMarkup(void) const {
        return true;
    }
};

/// \brief A trivial emitter that outputs syntax straight to the stream
///
/// This emitter does neither pretty printing nor markup.  It dumps any tokens
/// straight to the final output stream.  It can be used as the low-level back-end
/// for EmitPrettyPrint.
class EmitNoMarkup : public Emit {
    ostream* s; ///< The stream to output tokens to
public:
    EmitNoMarkup(void) : Emit() {
        s = (ostream*)0;
    } ///< Constructor
    virtual int4 beginDocument(void) {
        return 0;
    }
    virtual void endDocument(int4 id) {}
    virtual int4 beginFunction(const Funcdata* fd) {
        return 0;
    }
    virtual void endFunction(int4 id) {}
    virtual int4 beginBlock(const FlowBlock* bl) {
        return 0;
    }
    virtual void endBlock(int4 id) {}
    virtual void tagLine(void) {
        *s << endl;
        for (int4 i = indentlevel; i > 0; --i)
            *s << ' ';
    }
    virtual void tagLine(int4 indent) {
        *s << endl;
        for (int4 i = indent; i > 0; --i)
            *s << ' ';
    }
    virtual int4 beginReturnType(const Varnode* vn) {
        return 0;
    }
    virtual void endReturnType(int4 id) {}
    virtual int4 beginVarDecl(const Symbol* sym) {
        return 0;
    }
    virtual void endVarDecl(int4 id) {}
    virtual int4 beginStatement(const PcodeOp* op) {
        return 0;
    }
    virtual void endStatement(int4 id) {}
    virtual int4 beginFuncProto(void) {
        return 0;
    }
    virtual void endFuncProto(int4 id) {}
    virtual void tagVariable(const string& name, syntax_highlight hl, const Varnode* vn, const PcodeOp* op) {
        *s << name;
    }
    virtual void tagOp(const string& name, syntax_highlight hl, const PcodeOp* op) {
        *s << name;
    }
    virtual void tagFuncName(const string& name, syntax_highlight hl, const Funcdata* fd, const PcodeOp* op) {
        *s << name;
    }
    virtual void tagType(const string& name, syntax_highlight hl, const Datatype* ct) {
        *s << name;
    }
    virtual void tagField(const string& name, syntax_highlight hl, const Datatype* ct, int4 off, const PcodeOp* op) {
        *s << name;
    }
    virtual void tagBitField(const string& name, syntax_highlight hl, const Datatype* ct, int4 id, const PcodeOp* op) {
        *s << name;
    }
    virtual void tagComment(const string& name, syntax_highlight hl, const AddrSpace* spc, uintb off) {
        *s << name;
    }
    virtual void tagLabel(const string& name, syntax_highlight hl, const AddrSpace* spc, uintb off) {
        *s << name;
    }
    virtual void tagCaseLabel(const string& name, syntax_highlight hl, const PcodeOp* op, uintb value) {
        *s << name;
    }
    virtual void print(const string& data, syntax_highlight hl = no_color) {
        *s << data;
    }
    virtual int4 openParen(const string& paren, int4 id = 0) {
        *s << paren;
        parenlevel += 1;
        return id;
    }
    virtual void closeParen(const string& paren, int4 id) {
        *s << paren;
        parenlevel -= 1;
    }
    virtual void setOutputStream(ostream* t) {
        s = t;
    }
    virtual ostream* getOutputStream(void) const {
        return s;
    }
    virtual bool emitsMarkup(void) const {
        return false;
    }
};

/// \brief A token/command object in the pretty printing stream
///
/// The pretty printing algorithm (see EmitPrettyPrint) works on the stream of
/// tokens, constituting the content actually being output, plus additional
/// embedded commands made up begin/end or open/close pairs that delimit the
/// (hierarchy of) groups of tokens that should be printed as a unit. Instances
/// of this class represent all the possible elements of this stream.
///
/// All instances exhibit a broad \e printclass that generally reflects whether
/// the token is one of the begin/end delimiters or is actual content.
/// Instances also have a \e tag_type that indicate the specific function of the
/// token within the stream, which mirror the begin/end/open/close/tag methods
/// on the emitter classes (EmitMarkup).
class TokenSplit {
public:
    /// \brief An enumeration denoting the general class of a token
    enum printclass {
        begin,         ///< A token that starts a printing group
        end,           ///< A token that ends a printing group
        tokenstring,   ///< A token representing actual content
        tokenbreak,    ///< White space (where line breaks can be inserted)
        begin_indent,  ///< Start of a new nesting level
        end_indent,    ///< End of a nesting level
        begin_comment, ///< Start of a comment block
        end_comment,   ///< End of a comment block
        ignore         ///< Mark-up that doesn't affect pretty printing
    };

    /// \brief The exhaustive list of possible token types
    enum tag_type {
        docu_b,     ///< Start of a document
        docu_e,     ///< End of a document
        func_b,     ///< Start of a function body
        func_e,     ///< End of a function body
        bloc_b,     ///< Start of a control-flow section
        bloc_e,     ///< End of a control-flow section
        rtyp_b,     ///< Start of a return type declaration
        rtyp_e,     ///< End of a return type declaration
        vard_b,     ///< Start of a variable declaration
        vard_e,     ///< End of a variable declaration
        stat_b,     ///< Start of a statement
        stat_e,     ///< End of a statement
        prot_b,     ///< Start of a function prototype
        prot_e,     ///< End of a function prototype
        vari_t,     ///< A variable identifier
        op_t,       ///< An operator
        fnam_t,     ///< A function identifier
        type_t,     ///< A data-type identifier
        field_t,    ///< A field name for a structured data-type
        bitfield_t, ///< A bitfield name in a structured data-type
        comm_t,     ///< Part of a comment block
        label_t,    ///< A code label
        case_t,     ///< A case label
        synt_t,     ///< Other unspecified syntax
        opar_t,     ///< Open parenthesis
        cpar_t,     ///< Close parenthesis
        oinv_t,     ///< Start of an arbitrary (invisible) grouping
        cinv_t,     ///< End of an arbitrary (invisible) grouping
        spac_t,     ///< White space
        bump_t,     ///< Required line break
        line_t      ///< Required line break with one-time indent level
    };

private:
    tag_type tagtype;                ///< Type of token
    printclass delimtype;            ///< The general class of the token
    string tok;                      ///< Characters of token (if any)
    EmitMarkup::syntax_highlight hl; ///< Highlighting for token
    // Additional markup elements for token
    const PcodeOp* op; ///< Pcode-op associated with \b this token
    union {
        const Varnode* vn;              ///< Associated Varnode
        const FlowBlock* bl;            ///< Associated Control-flow
        const Funcdata* fd;             ///< Associated Function
        const Datatype* ct;             ///< Associated Data-type
        const AddrSpace* spc;           ///< Associated Address
        const Symbol* symbol;           ///< Associated Symbol being displayed
    } ptr_second;                       ///< Additional markup associated with the token
    uintb off;                          ///< Offset associated either with address or field markup
    int4 indentbump;                    ///< Amount to indent if a line breaks
    int4 numspaces;                     ///< Number of spaces in a whitespace token (\e tokenbreak)
    int4 size;                          ///< Number of content characters or other size information
    int4 count;                         ///< Associated id (for matching begin/end pairs)
    static thread_local int4 countbase; ///< Per-worker counter for unique begin/end pair ids.
public:
    TokenSplit(void) {} ///< Constructor

    /// Resets token IDs at the start of one independently rendered decompilation.
    static void resetCountBase(void) {
        countbase = 0;
    }

    /// \brief Create a "begin document" command
    ///
    /// \return an id associated with the document
    int4 beginDocument(void) {
        tagtype = docu_b;
        delimtype = begin;
        size = 0;
        count = countbase++;
        return count;
    }

    /// \brief Create an "end document" command
    ///
    /// \param id is the id associated with the document (as returned by beginDocument)
    void endDocument(int4 id) {
        tagtype = docu_e;
        delimtype = end;
        size = 0;
        count = id;
    }

    /// \brief Create a "begin function body" command
    ///
    /// \return an id associated with the function body
    int4 beginFunction(const Funcdata* f) {
        tagtype = func_b;
        delimtype = begin;
        size = 0;
        ptr_second.fd = f;
        count = countbase++;
        return count;
    }

    /// \brief Create an "end function body" command
    ///
    /// \param id is the id associated with the function body (as returned by beginFunction)
    void endFunction(int4 id) {
        tagtype = func_e;
        delimtype = end;
        size = 0;
        count = id;
    }

    /// \brief Create a "begin control-flow element" command
    ///
    /// \param b is the block structure object associated with the section
    /// \return an id associated with the section
    int4 beginBlock(const FlowBlock* b) {
        tagtype = bloc_b;
        delimtype = ignore;
        ptr_second.bl = b;
        count = countbase++;
        return count;
    }

    /// \brief Create an "end control-flow element" command
    ///
    /// \param id is the id associated with the section (as returned by beginBlock)
    void endBlock(int4 id) {
        tagtype = bloc_e;
        delimtype = ignore;
        count = id;
    }

    /// \brief Create a "begin return type declaration" command
    ///
    /// \param v (if non-null) is the storage location for the return value
    /// \return an id associated with the return type
    int4 beginReturnType(const Varnode* v) {
        tagtype = rtyp_b;
        delimtype = begin;
        ptr_second.vn = v;
        count = countbase++;
        return count;
    }

    /// \brief Create an "end return type declaration" command
    ///
    /// \param id is the id associated with the return type (as returned by beginReturnType)
    void endReturnType(int4 id) {
        tagtype = rtyp_e;
        delimtype = end;
        count = id;
    }

    /// \brief Create a "begin variable declaration" command
    ///
    /// \param sym is the symbol being declared
    /// \return an id associated with the declaration
    int4 beginVarDecl(const Symbol* sym) {
        tagtype = vard_b;
        delimtype = begin;
        ptr_second.symbol = sym;
        count = countbase++;
        return count;
    }

    /// \brief Create an "end variable declaration" command
    ///
    /// \param id is the id associated with the declaration (as returned by beginVarDecl)
    void endVarDecl(int4 id) {
        tagtype = vard_e;
        delimtype = end;
        count = id;
    }

    /// \brief Create a "begin source code statement" command
    ///
    /// \param o is the root p-code operation of the statement
    /// \return an id associated with the statement
    int4 beginStatement(const PcodeOp* o) {
        tagtype = stat_b;
        delimtype = begin;
        op = o;
        count = countbase++;
        return count;
    }

    /// \brief Create an "end source code statement" command
    ///
    /// \param id is the id associated with the statement (as returned by beginStatement)
    void endStatement(int4 id) {
        tagtype = stat_e;
        delimtype = end;
        count = id;
    }

    /// \brief Create a "begin function prototype declaration" command
    ///
    /// \return an id associated with the prototype
    int4 beginFuncProto(void) {
        tagtype = prot_b;
        delimtype = begin;
        count = countbase++;
        return count;
    }

    /// \brief Create an "end function prototype declaration" command
    ///
    /// \param id is the id associated with the prototype (as returned by beginFuncProto)
    void endFuncProto(int4 id) {
        tagtype = prot_e;
        delimtype = end;
        count = id;
    }

    /// \brief Create a variable identifier token
    ///
    /// \param name is the character data for the identifier
    /// \param h indicates how the identifier should be highlighted
    /// \param v is the Varnode representing the variable within the syntax tree
    /// \param o is a p-code operation related to the use of the variable (may be null)
    void tagVariable(const string& name, EmitMarkup::syntax_highlight h, const Varnode* v, const PcodeOp* o) {
        tok = name;
        size = tok.size();
        tagtype = vari_t;
        delimtype = tokenstring;
        hl = h;
        ptr_second.vn = v;
        op = o;
    }

    /// \brief Create an operator token
    ///
    /// \param name is the character data for the emitted representation
    /// \param h indicates how the token should be highlighted
    /// \param o is the PcodeOp object associated with the operation with the syntax tree
    void tagOp(const string& name, EmitMarkup::syntax_highlight h, const PcodeOp* o) {
        tok = name;
        size = tok.size();
        tagtype = op_t;
        delimtype = tokenstring;
        hl = h;
        op = o;
    }

    /// \brief Create a function identifier token
    ///
    /// \param name is the character data for the identifier
    /// \param h indicates how the identifier should be highlighted
    /// \param f is the function
    /// \param o is the CALL operation associated within the syntax tree or null for a declaration
    void tagFuncName(const string& name, EmitMarkup::syntax_highlight h, const Funcdata* f, const PcodeOp* o) {
        tok = name;
        size = tok.size();
        tagtype = fnam_t;
        delimtype = tokenstring;
        hl = h;
        ptr_second.fd = f;
        op = o;
    }

    /// \brief Create a data-type identifier token
    ///
    /// \param name is the character data for the identifier
    /// \param h indicates how the identifier should be highlighted
    /// \param ct is the data-type description object
    void tagType(const string& name, EmitMarkup::syntax_highlight h, const Datatype* ct) {
        tok = name;
        size = tok.size();
        tagtype = type_t;
        delimtype = tokenstring;
        hl = h;
        ptr_second.ct = ct;
    }

    /// \brief Create an identifier for a field within a structured data-type
    ///
    /// \param name is the character data for the identifier
    /// \param h indicates how the identifier should be highlighted
    /// \param ct is the structured data-type containing the field
    /// \param o is the (byte) offset of the field within its structured data-type
    /// \param inOp is the PcodeOp associated with the field (usually PTRSUB or SUBPIECE)
    void tagField(const string& name, EmitMarkup::syntax_highlight h, const Datatype* ct, int4 o, const PcodeOp* inOp) {
        tok = name;
        size = tok.size();
        tagtype = field_t;
        delimtype = tokenstring;
        hl = h;
        ptr_second.ct = ct;
        off = (uintb)o;
        op = inOp;
    }

    /// \brief Create an identifier for a bitfield within a structured data-type
    ///
    /// \param name is the character data for the identifier
    /// \param h indicates how the identifier should be highlighted
    /// \param ct is the structured data-type containing the field
    /// \param id is an identifier for the field within its structured data-type
    /// \param inOp is the PcodeOp associated with the field (usually PTRSUB or SUBPIECE)
    void tagBitField(const string& name, EmitMarkup::syntax_highlight h, const Datatype* ct, int4 id,
                     const PcodeOp* inOp) {
        tok = name;
        size = tok.size();
        tagtype = bitfield_t;
        delimtype = tokenstring;
        hl = h;
        ptr_second.ct = ct;
        off = (uintb)id;
        op = inOp;
    }

    /// \brief Create a comment string in the generated source code
    ///
    /// \param name is the character data for the comment
    /// \param h indicates how the comment should be highlighted
    /// \param s is the address space of the address where the comment is attached
    /// \param o is the offset of the address where the comment is attached
    void tagComment(const string& name, EmitMarkup::syntax_highlight h, const AddrSpace* s, uintb o) {
        tok = name;
        size = tok.size();
        ptr_second.spc = s;
        off = o;
        tagtype = comm_t;
        delimtype = tokenstring;
        hl = h;
    }

    /// \brief Create a code label identifier token
    ///
    /// \param name is the character data of the label
    /// \param h indicates how the label should be highlighted
    /// \param s is the address space of the code address being labeled
    /// \param o is the offset of the code address being labeled
    void tagLabel(const string& name, EmitMarkup::syntax_highlight h, const AddrSpace* s, uintb o) {
        tok = name;
        size = tok.size();
        ptr_second.spc = s;
        off = o;
        tagtype = label_t;
        delimtype = tokenstring;
        hl = h;
    }

    /// \brief Create a \e case label token
    ///
    /// \param name is the character data of the label
    /// \param h indicates how the label should be highlighted
    /// \param inOp is the first PcodeOp in the \e case block
    /// \param intValue is the constant value underlying the case label
    void tagCaseLabel(const string& name, EmitMarkup::syntax_highlight h, const PcodeOp* inOp, uintb intValue) {
        tok = name;
        size = tok.size();
        op = inOp;
        off = intValue;
        tagtype = case_t;
        delimtype = tokenstring;
        hl = h;
    }

    /// \brief Create a token for other (more unusual) syntax in source code
    ///
    /// \param data is the character data of the syntax being emitted
    /// \param h indicates how the syntax should be highlighted
    void print(const string& data, EmitMarkup::syntax_highlight h) {
        tok = data;
        size = tok.size();
        tagtype = synt_t;
        delimtype = tokenstring;
        hl = h;
    }

    /// \brief Create an open parenthesis
    ///
    /// \param paren is the open parenthesis character to emit
    /// \param id is an id to associate with the parenthesis
    void openParen(const string& paren, int4 id) {
        tok = paren;
        size = 1;
        tagtype = opar_t;
        delimtype = tokenstring;
        count = id;
    }

    /// \brief Create a close parenthesis
    ///
    /// \param paren is the close parenthesis character to emit
    /// \param id is the id associated with the matching open parenthesis (as returned by openParen)
    void closeParen(const string& paren, int4 id) {
        tok = paren;
        size = 1;
        tagtype = cpar_t;
        delimtype = tokenstring;
        count = id;
    }

    /// \brief Create a "start a printing group" command
    ///
    /// \return an id associated with the group
    int4 openGroup(void) {
        tagtype = oinv_t;
        delimtype = begin;
        count = countbase++;
        return count;
    }

    /// \brief Create an "end a printing group" command
    ///
    /// \param id is the id associated with the group (as returned by openGroup)
    void closeGroup(int4 id) {
        tagtype = cinv_t;
        delimtype = end;
        count = id;
    }

    /// \brief Create a "start a new indent level" command
    ///
    /// \param bump the number of additional characters to indent
    /// \return an id associated with the nesting
    int4 startIndent(int4 bump) {
        tagtype = bump_t;
        delimtype = begin_indent;
        indentbump = bump;
        size = 0;
        count = countbase++;
        return count;
    }

    /// \brief Create an "end an indent level" command
    ///
    /// \param id is the id associated with the nesting (as returned by startIndent)
    void stopIndent(int4 id) {
        tagtype = bump_t;
        delimtype = end_indent;
        size = 0;
        count = id;
    }

    /// \brief Create a "start a comment block" command
    ///
    /// \return an id associated with the comment block
    int4 startComment(void) {
        tagtype = oinv_t;
        delimtype = begin_comment;
        count = countbase++;
        return count;
    }

    /// \brief Create an "end a comment block" command
    ///
    /// \param id is the id associated with the block (as returned by startComment)
    void stopComment(int4 id) {
        tagtype = cinv_t;
        delimtype = end_comment;
        count = id;
    }

    /// \brief Create a whitespace token
    ///
    /// \param num is the number of space characters to emit
    /// \param bump is the number of characters to indent if the spaces force a line break
    void spaces(int4 num, int4 bump) {
        tagtype = spac_t;
        delimtype = tokenbreak;
        numspaces = num;
        indentbump = bump;
    }

    /// \brief Create a line break token
    void tagLine(void) {
        tagtype = bump_t;
        delimtype = tokenbreak;
        numspaces = 999999;
        indentbump = 0;
    }

    /// \brief Create a line break token with special indentation
    void tagLine(int4 indent) {
        tagtype = line_t;
        delimtype = tokenbreak;
        numspaces = 999999;
        indentbump = indent;
    }

    void print(Emit* emit) const; ///< Send \b this token to emitter
    int4 getIndentBump(void) const {
        return indentbump;
    } ///< Get the extra indent after a line break
    int4 getNumSpaces(void) const {
        return numspaces;
    } ///< Get the number of characters of whitespace
    int4 getSize(void) const {
        return size;
    } ///< Get the number of content characters
    void setSize(int4 sz) {
        size = sz;
    } ///< Set the number of content characters
    printclass getClass(void) const {
        return delimtype;
    } ///< Get the print class of \b this
    tag_type getTag(void) const {
        return tagtype;
    } ///< Get \b this tag type
#ifdef PRETTY_DEBUG
    int4 getCount(void) const {
        return count;
    } ///< Get the delimiter id
    void printDebug(ostream& s) const; ///< Print \b this token to stream for debugging
#endif
};

/// \brief A circular buffer template
///
/// A circular buffer implementation that can act as a stack: push(), pop().
/// Or it can act as a queue: push(), popbottom().  The size of the buffer can be expanded
/// on the fly using expand(). The object being buffered must support a void constructor and
/// the assignment operator.  Objects can also be looked up via an integer reference.
template <typename _type> class circularqueue {
    _type* cache; ///< An array of the template object
    int4 left;    ///< Index within the array of the leftmost object in the queue
    int4 right;   ///< Index within the array of the rightmost object in the queue
    int4 max;     ///< Size of the array
public:
    circularqueue(int4 sz); ///< Construct queue of a given size
    ~circularqueue(void);   ///< Destructor
    void setMax(int4 sz);   ///< Establish a new maximum queue size
    int4 getMax(void) const {
        return max;
    } ///< Get the maximum queue size
    void expand(int4 amount); ///< Expand the (maximum) size of the queue
    void clear(void) {
        left = 1;
        right = 0;
    } ///< Clear the queue
    bool empty(void) const {
        return (left == (right + 1) % max);
    } ///< Is the queue empty
    int4 topref(void) const {
        return right;
    } ///< Get a reference to the last object on the queue/stack
    int4 bottomref(void) const {
        return left;
    } ///< Get a reference to the first object on the queue/stack
    _type& ref(int4 r) {
        return cache[r];
    } ///< Retrieve an object by its reference
    _type& top(void) {
        return cache[right];
    } ///< Get the last object on the queue/stack
    _type& bottom(void) {
        return cache[left];
    } ///< Get the first object on the queue/stack
    _type& push(void) {
        right = (right + 1) % max;
        return cache[right];
    } ///< Push a new object onto the queue/stack
    _type& pop(void) {
        int4 tmp = right;
        right = (right + max - 1) % max;
        return cache[tmp];
    } ///< Pop the (last) object on the stack
    _type& popbottom(void) {
        int4 tmp = left;
        left = (left + 1) % max;
        return cache[tmp];
    } ///< Get the (next) object in the queue
};

/// \param sz is the maximum number of objects the queue will hold
template <typename _type> circularqueue<_type>::circularqueue(int4 sz) {
    max = sz;
    left = 1; // Set queue to be empty
    right = 0;
    cache = new _type[sz];
}

template <typename _type> circularqueue<_type>::~circularqueue(void) {
    delete[] cache;
}

/// This destroys the old queue and reallocates a new queue with the given maximum size
/// \param sz the maximum size of the new queue
template <typename _type> void circularqueue<_type>::setMax(int4 sz) {
    if (max != sz) {
        delete[] cache;
        max = sz;
        cache = new _type[sz];
    }
    left = 1; // This operation empties queue
    right = 0;
}

/// Expand the maximum size of \b this queue.  Objects currently in the queue
/// are preserved, which involves copying the objects. This routine invalidates
/// references referring to objects currently in the queue, although the references
/// can be systematically adjusted to be valid again.
/// \param amount is the number of additional objects the resized queue will support
template <typename _type> void circularqueue<_type>::expand(int4 amount) {
    _type* newcache = new _type[max + amount];

    int4 i = left;
    int4 j = 0;

    // Assume there is at least one element in queue
    while (i != right) {
        newcache[j++] = cache[i];
        i = (i + 1) % max;
    }
    newcache[j] = cache[i]; // Copy rightmost
    left = 0;
    right = j;

    delete[] cache;
    cache = newcache;
    max += amount;
}

/// \brief A generic source code pretty printer
///
/// This pretty printer is based on the standard Derek C. Oppen pretty printing
/// algorithm. It allows configurable indenting, spacing, and line breaks that enhances
/// the readability of the high-level language output. It makes use of the extra
/// information inherent in the AST to make decisions about how to best print language
/// statements. It attempts to abstract the main formatting elements of imperative
/// languages:  statements, code blocks, declarations, etc., and so should be largely
/// language independent. In this way, the main language emitter doesn't have to worry
/// about formatting issues.
///
/// This emitter encapsulates a lower-level emitter that does the final emitting to
/// stream and may add markup.
class EmitPrettyPrint : public Emit {
#ifdef PRETTY_DEBUG
    vector<int4> checkid;
#endif
    Emit* lowlevel;                     ///< The low-level emitter
    vector<int4> indentstack;           ///< Space available for currently active nesting levels
    int4 spaceremain;                   ///< Space remaining in current line
    int4 maxlinesize;                   ///< Maximum number of characters allowed in a line
    int4 leftotal;                      ///< # of characters committed from the current line
    int4 rightotal;                     ///< # of characters yet to be committed from the current line
    bool needbreak;                     ///< \b true if break needed before next token
    bool commentmode;                   ///< \b true if in the middle of a comment
    string commentfill;                 ///< Used to fill comments if line breaks are forced
    circularqueue<int4> scanqueue;      ///< References to current \e open and \e whitespace tokens
    circularqueue<TokenSplit> tokqueue; ///< The full stream of tokens
    void expand(void);                  ///< Expand the stream buffer
    void checkstart(void);              ///< Enforce whitespace for a \e start token
    void checkend(void);                ///< Enforce whitespace for an \e end token
    void checkstring(void);             ///< Enforce whitespace for a \e content token
    void checkbreak(void);              ///< Enforce whitespace for a line break
    void overflow(void);                ///< Reset indenting levels to accommodate a token that won't fit
    void print(const TokenSplit& tok);  ///< Output the given token to the low-level emitter
    void advanceleft(void);             ///< Emit tokens that have been fully committed
    void scan(void);                    ///< Process a new token
    void resetDefaultsPrettyPrint(void) {
        setMaxLineSize(100);
    } ///< Reset the defaults
public:
    EmitPrettyPrint(void); ///< Construct with an initial maximum line size
    virtual ~EmitPrettyPrint(void);
    virtual int4 beginDocument(void);
    virtual void endDocument(int4 id);
    virtual int4 beginFunction(const Funcdata* fd);
    virtual void endFunction(int4 id);
    virtual int4 beginBlock(const FlowBlock* bl);
    virtual void endBlock(int4 id);
    virtual void tagLine(void);
    virtual void tagLine(int4 indent);
    virtual int4 beginReturnType(const Varnode* vn);
    virtual void endReturnType(int4 id);
    virtual int4 beginVarDecl(const Symbol* sym);
    virtual void endVarDecl(int4 id);
    virtual int4 beginStatement(const PcodeOp* op);
    virtual void endStatement(int4 id);
    virtual int4 beginFuncProto(void);
    virtual void endFuncProto(int4 id);
    virtual void tagVariable(const string& name, syntax_highlight hl, const Varnode* vn, const PcodeOp* op);
    virtual void tagOp(const string& name, syntax_highlight hl, const PcodeOp* op);
    virtual void tagFuncName(const string& name, syntax_highlight hl, const Funcdata* fd, const PcodeOp* op);
    virtual void tagType(const string& name, syntax_highlight hl, const Datatype* ct);
    virtual void tagField(const string& name, syntax_highlight hl, const Datatype* ct, int4 off, const PcodeOp* op);
    virtual void tagBitField(const string& name, syntax_highlight hl, const Datatype* ct, int4 id, const PcodeOp* op);
    virtual void tagComment(const string& name, syntax_highlight hl, const AddrSpace* spc, uintb off);
    virtual void tagLabel(const string& name, syntax_highlight hl, const AddrSpace* spc, uintb off);
    virtual void tagCaseLabel(const string& name, syntax_highlight hl, const PcodeOp* op, uintb value);
    virtual void print(const string& data, syntax_highlight hl = no_color);
    virtual int4 openParen(const string& paren, int4 id = 0);
    virtual void closeParen(const string& paren, int4 id);
    virtual int4 openGroup(void);
    virtual void closeGroup(int4 id);
    virtual void clear(void);
    virtual void setOutputStream(ostream* t) {
        lowlevel->setOutputStream(t);
    }
    virtual ostream* getOutputStream(void) const {
        return lowlevel->getOutputStream();
    }
    virtual void setPackedOutput(bool val) {
        lowlevel->setPackedOutput(val);
    }
    virtual void spaces(int4 num, int4 bump = 0);
    virtual int4 startIndent(void);
    virtual void stopIndent(int4 id);
    virtual int4 startComment(void);
    virtual void stopComment(int4 id);
    virtual void flush(void);
    virtual void setMaxLineSize(int4 val);
    virtual int4 getMaxLineSize(void) const {
        return maxlinesize;
    }
    virtual void setCommentFill(const string& fill) {
        commentfill = fill;
    }
    virtual bool emitsMarkup(void) const {
        return lowlevel->emitsMarkup();
    }
    virtual void resetDefaults(void);
    virtual void setMarkup(bool val);
};

/// \brief Helper class for sending cancelable print commands to an ExitXml
///
/// The PendPrint is issued as a placeholder for commands to the emitter using its
/// setPendingPrint() method.  The callback() method is overridden to tailor the exact
/// sequence of print commands.  The print commands will be executed prior to the next
/// tagLine() call to the emitter, unless the PendPrint is cancelled.
class PendPrint {
public:
    virtual ~PendPrint(void) {}            ///< Destructor
    virtual void callback(Emit* emit) = 0; ///< Callback that executes the actual print commands
};

inline void Emit::emitPending(void) {
    if (pendPrint != (PendPrint*)0) {
        PendPrint* tmp = pendPrint;
        pendPrint = (PendPrint*)0; // Clear pending before callback
        tmp->callback(this);
    }
}

// Converted declaration source: cast_interface.cppm

class Varnode;
class PcodeOp;

/// \brief A strategy for applying type casts
///
/// A \e cast operation in C or other languages masks a variety of possible low-level conversions,
/// such as extensions, truncations, integer to floating-point, etc. On top of this, languages allow
/// many of these types of operations to be \e implied in the source code, with no explicit token
/// representing the conversion.  Conversions happen automatically for things like \e integer \e promotion,
/// between different sizes (of integers), and between signed and unsigned data-type variants.
///
/// This class is the API for making four kinds of decisions:
///   - Do we need a cast operator for a given assignment
///   - Does the given conversion operation need to be represented as a cast
///   - Does the given extension or comparison match with the expected level of integer promotion
///   - What data-type is produced by a particular integer arithmetic operation
class CastStrategy {
public:
    /// \brief Types of integer promotion
    ///
    /// For many languages, small integers are automatically \e promoted to a standard size. The decompiler
    /// describes how an expression is or will be affected by integer promotion, using these codes
    enum IntPromotionCode {
        NO_PROMOTION = -1,      ///< There is no integer promotion
        UNKNOWN_PROMOTION = 0,  ///< The type of integer promotion cannot be determined
        UNSIGNED_EXTENSION = 1, ///< The value is promoted using unsigned extension
        SIGNED_EXTENSION = 2,   ///< The value is promoted using signed extension
        EITHER_EXTENSION = 3    ///< The value is promoted using either signed or unsigned extension
    };

protected:
    TypeFactory* tlst; ///< Type factory associated with the Architecture
    int4 promoteSize;  ///< Size of \b int data-type, (size that integers get promoted to)
public:
    CastStrategy(void) {}                ///< Constructor
    void setTypeFactory(TypeFactory* t); ///< Establish the data-type factory
    virtual ~CastStrategy(void) {}       ///< Destructor

    /// \brief Decide on integer promotion by examining just local properties of the given Varnode
    ///
    /// \param vn is the given Varnode
    /// \param op is the PcodeOp reading the Varnode
    /// \return an IntPromotionCode (excluding NO_PROMOTION)
    virtual int4 localExtensionType(const Varnode* vn, const PcodeOp* op) const = 0;

    /// \brief Calculate the integer promotion code of a given Varnode
    ///
    /// Recursively examine the expression defining the Varnode as necessary
    /// \param vn is the given Varnode
    /// \return the IntPromotionCode
    virtual int4 intPromotionType(const Varnode* vn) const = 0;

    /// \brief Check if integer promotion forces a cast for the given comparison op and slot
    ///
    /// Compute to what level the given slot has seen integer promotion and if
    /// a cast is required before the comparison operator makes sense.
    /// \param op is the given comparison operator
    /// \param slot is the input slot being tested
    /// \return \b true if a cast is required before comparing
    virtual bool checkIntPromotionForCompare(const PcodeOp* op, int4 slot) const = 0;

    /// \brief Check if integer promotion forces a cast for the input to the given extension.
    ///
    /// Compute to what level the given slot has seen integer promotion and if
    /// a cast is required before the extension operator makes sense.
    /// \param op is the given extension operator INT_ZEXT or INT_SEXT
    /// \return \b true if a cast is required before extending
    virtual bool checkIntPromotionForExtension(const PcodeOp* op) const = 0;

    /// \brief Is the given ZEXT/SEXT cast implied by the expression its in?
    ///
    /// We've already determined that the given ZEXT or SEXT op can be viewed as a natural \e cast operation.
    /// Determine if the cast is implied by the expression its and doesn't need to be printed.
    /// \param op is the given ZEXT or SEXT PcodeOp
    /// \param readOp is the PcodeOp consuming the output of the extensions (or null)
    /// \return \b true if the op as a cast does not need to be printed
    virtual bool isExtensionCastImplied(const PcodeOp* op, const PcodeOp* readOp) const = 0;

    /// \brief Does there need to be a visible cast between the given data-types
    ///
    /// The cast is from a \e current data-type to an \e expected data-type. NULL is returned
    /// if no cast is required, otherwise the data-type to cast to (usually the expected data-type)
    /// is returned.
    /// \param reqtype is the \e expected data-type
    /// \param curtype is the \e current data-type
    /// \param care_uint_int is \b true if we care about a change in signedness
    /// \param care_ptr_uint is \b true if we care about conversions between pointers and unsigned values
    /// \return NULL to indicate no cast, or the data-type to cast to
    virtual Datatype* castStandard(Datatype* reqtype, Datatype* curtype, bool care_uint_int,
                                   bool care_ptr_uint) const = 0;

    /// \brief What is the output data-type produced by the given integer arithmetic operation
    ///
    /// \param op is the given operation
    /// \return the output data-type
    virtual Datatype* arithmeticOutputStandard(const PcodeOp* op) = 0;

    /// \brief Is truncating an input data-type, producing an output data-type, considered a cast
    ///
    /// Data-types must be provided from the input and output of a SUBPIECE operation.
    /// \param outtype is the output data-type
    /// \param intype is the input data-type
    /// \param offset is number of bytes truncated by the SUBPIECE
    /// \return \b true if the SUBPIECE should be represented as a cast
    virtual bool isSubpieceCast(Datatype* outtype, Datatype* intype, uint4 offset) const = 0;

    /// \brief Is the given data-type truncation considered a cast, given endianness concerns.
    ///
    /// This is equivalent to isSubpieceCast() but where the truncation is accomplished by pulling
    /// bytes directly out of memory.  We assume the input data-type is layed down in memory, and
    /// we pull the output value starting at a given byte offset.
    /// \param outtype is the output data-type
    /// \param intype is the input data-type
    /// \param offset is the given byte offset (into the input memory)
    /// \param isbigend is \b true if the address space holding the memory is big endian.
    /// \return \b true if the truncation should be represented as a cast
    virtual bool isSubpieceCastEndian(Datatype* outtype, Datatype* intype, uint4 offset, bool isbigend) const = 0;

    /// \brief Is sign-extending an input data-type, producing an output data-type, considered a cast
    ///
    /// Data-types must be provided from the input and output of an INT_SEXT operation.
    /// \param outtype is the output data-type
    /// \param intype is the input data-type
    /// \return \b true if the INT_SEXT should be represented as a cast
    virtual bool isSextCast(Datatype* outtype, Datatype* intype) const = 0;

    /// \brief Is zero-extending an input data-type, producing an output data-type, considered a cast
    ///
    /// Data-types must be provided from the input and output of an INT_ZEXT operation.
    /// \param outtype is the output data-type
    /// \param intype is the input data-type
    /// \return \b true if the INT_ZEXT should be represented as a cast
    virtual bool isZextCast(Datatype* outtype, Datatype* intype) const = 0;

    /// \brief Check if a constant input should be explicitly labeled as an \e unsigned token
    bool markExplicitUnsigned(PcodeOp* op, int4 slot) const;

    /// \brief Check is a constant input should be explicitly labeled as a \e long integer token
    bool markExplicitLongSize(PcodeOp* op, int4 slot) const;

    /// \brief For the given PcodeOp, does it matter if a constant operand is presented as a character or integer
    ///
    /// In most languages, character constants are promoted to integers as a matter of course, so it
    /// doesn't matter if the constant is represented as an integer (a string of digits) or a character
    /// (surrounded by quotes). But its possible that a particular operator does care. If the operator
    /// needs an explicit character representation for an operand with a character data-type, return \b true.
    /// \param vn is the constant with character data-type
    /// \param op is the given PcodeOp which reads the constant (may be null)
    /// \return \b true if the constant must be represented as an explicit character
    bool caresAboutCharRepresentation(const Varnode* vn, const PcodeOp* op) const {
        return false;
    }
};

/// \brief Casting strategies that are specific to the C language
class CastStrategyC : public CastStrategy {
public:
    virtual int4 localExtensionType(const Varnode* vn, const PcodeOp* op) const;
    virtual int4 intPromotionType(const Varnode* vn) const;
    virtual bool checkIntPromotionForCompare(const PcodeOp* op, int4 slot) const;
    virtual bool checkIntPromotionForExtension(const PcodeOp* op) const;
    virtual bool isExtensionCastImplied(const PcodeOp* op, const PcodeOp* readOp) const;
    virtual Datatype* castStandard(Datatype* reqtype, Datatype* curtype, bool care_uint_int, bool care_ptr_uint) const;
    virtual Datatype* arithmeticOutputStandard(const PcodeOp* op);
    virtual bool isSubpieceCast(Datatype* outtype, Datatype* intype, uint4 offset) const;
    virtual bool isSubpieceCastEndian(Datatype* outtype, Datatype* intype, uint4 offset, bool isbigend) const;
    virtual bool isSextCast(Datatype* outtype, Datatype* intype) const;
    virtual bool isZextCast(Datatype* outtype, Datatype* intype) const;
};

/// \brief Casting strategies that are specific to the Java language
///
/// This is nearly identical to the strategy for C, but there is some change to account
/// for the way object references are encoded as pointer data-types within the
/// decompiler's data-type system.
class CastStrategyJava : public CastStrategyC {
public:
    virtual Datatype* castStandard(Datatype* reqtype, Datatype* curtype, bool care_uint_int, bool care_ptr_uint) const;
    virtual bool isZextCast(Datatype* outtype, Datatype* intype) const;
};

// Converted declaration source: printlanguage_interface.cppm

class PrintLanguage;
class ResolvedUnion;

/// \brief Base class for high-level language capabilities
///
/// This class is overridden to introduce a new high-level language back-end
/// to the system. A static singleton is instantiated to automatically
/// register the new capability with the system. A static array keeps track of
/// all the registered capabilities.
///
/// The singleton is registered with a name, which the user can use to select the language, and
/// it acts as a factory for the main language printing class for the capability,
/// which must be derived from PrintLanguage.  The factory method for the capability to override
/// is buildLanguage().
class PrintLanguageCapability : public CapabilityPoint {
    static vector<PrintLanguageCapability*> thelist; ///< The static array of registered high-level languages
protected:
    string name;    ///< Unique identifier for language capability
    bool isdefault; ///< Set to \b true to treat \b this as the default language
public:
    const string& getName(void) const {
        return name;
    } ///< Get the high-level language name
    virtual void initialize(void);

    /// \brief Build the main PrintLanguage object corresponding to \b this capability
    ///
    /// An Architecture will call this once. All decompiling from this Architecture will use this same emitter.
    /// \param glb is the Architecture that will own the new emitter
    /// \return the instantiated PrintLanguage emittter
    virtual PrintLanguage* buildLanguage(Architecture* glb) = 0;

    static PrintLanguageCapability* getDefault(void);                   ///< Retrieve the default language capability
    static PrintLanguageCapability* findCapability(const string& name); ///< Find a language capability by name
};

class JumpTable;
export class BlockGraph;
export class BlockBasic;
export class BlockList;
export class BlockCopy;
export class BlockGoto;
export class BlockIf;
export class BlockCondition;
export class BlockWhileDo;
export class BlockDoWhile;
export class BlockInfLoop;
export class BlockSwitch;
class Scope;
class Symbol;
class EquateSymbol;
class Comment;

/// \brief A token representing an operator in the high-level language
///
/// The token knows how to print itself and other syntax information like
/// precedence level and associativity within the language, desired spacing,
/// and how operator groups its input expressions. Note that an operator has
/// a broader meaning than just p-code operators in this context.
class OpToken {
public:
    /// \brief The possible types of operator token
    enum tokentype {
        binary,        ///< Binary operator form (printed between its inputs)
        unary_prefix,  ///< Unary operator form (printed before its input)
        postsurround,  ///< Function or array operator form
        presurround,   ///< Modifier form (like a cast operation)
        space,         ///< No explicitly printed token
        hiddenfunction ///< Operation that isn't explicitly printed
    };
    string print1;    ///< Printing characters for the token
    string print2;    ///< (terminating) characters for the token
    int4 stage;       ///< Additional elements consumed from the RPN stack when emitting this token
    int4 precedence;  ///< Precedence level of this token (higher binds more tightly)
    bool associative; ///< True if the operator is associative
    tokentype type;   ///< The basic token type
    int4 spacing;     ///< Spaces to print around operator
    int4 bump;        ///< Spaces to indent if we break here
    OpToken* negate;  ///< The token representing the negation of this token
};

/// \brief The base class API for emitting a high-level language
///
/// Instances of this object are responsible for converting a function's
/// (transformed) data-flow graph into the final stream of tokens of a high-level
/// source code language.  There a few main entry points including:
///   - docFunction()
///   - docAllGlobals()
///   - docTypeDefinitions()
///
/// The system is responsible for printing:
///   - Control-flow structures
///   - Expressions
///   - Type declarations
///   - Function prototypes
///   - Comments
///
/// As part of all this printing, the system is also responsible for
///   - Emitting integers, floats, and character constants
///   - Placing parentheses within expressions to properly represent data-flow
///   - Deciding whether \e cast operations need an explicit cast token
///   - Indenting and line wrapping
///
/// To accomplish this, the API is broken up into three sections. The first section
/// are the main entry point 'doc' methods. The second section are 'emit' methods, which
/// are responsible for printing a representation of a particular high-level code construct.
/// The third section are 'push' and 'op' methods, which are responsible for walking expression trees.
/// The order in which tokens are emitted for an expression is determined by a
/// Reverse Polish Notation (RPN) stack, that the 'push' methods manipulate. Operators and variables
/// are \e pushed onto this stack and are ultimately \e emitted in the correct order.
///
/// The base class provides a generic \e printing \e modifications stack and a \e symbol \e scope
/// stack to provide a printing context mechanism for derived classes.
class PrintLanguage {
public:
    static const string OPEN_PAREN;  ///< "(" token
    static const string CLOSE_PAREN; ///< ")" token

    /// \brief Possible context sensitive modifiers to how tokens get emitted
    enum modifiers {
        force_hex = 1,            ///< Force printing of hex
        force_dec = 2,            ///< Force printing of dec
        bestfit = 4,              ///< Decide on most aesthetic form
        force_scinote = 8,        ///< Force scientific notation for floats
        force_pointer = 0x10,     ///< Force '*' notation for pointers
        print_load_value = 0x20,  ///< Hide pointer deref for load with other ops
        print_store_value = 0x40, ///< Hide pointer deref for store with other ops
        no_branch = 0x80,         ///< Do not print branch instruction
        only_branch = 0x100,      ///< Print only the branch instruction
        comma_separate = 0x200,   ///< Statements within condition
        flat = 0x400,             ///< Do not print block structure
        falsebranch = 0x800,      ///< Print the false branch (for flat)
        nofallthru = 0x1000,      ///< Fall-thru no longer exists
        negatetoken = 0x2000,     ///< Print the token representing the negation of current token
        hide_thisparam = 0x4000,  ///< Do not print the 'this' parameter in argument lists
        pending_brace = 0x8000    ///< The current block may need to surround itself with additional braces
    };
    /// \brief Possible types of Atom
    enum tagtype {
        syntax,        ///< Emit atom as syntax
        vartoken,      ///< Emit atom as variable
        functoken,     ///< Emit atom as function name
        optoken,       ///< Emit atom as operator
        typetoken,     ///< Emit atom as operator
        fieldtoken,    ///< Emit atom as structure field
        bitfieldtoken, ///< Emit atom as structure bitfield
        casetoken,     ///< Emit atom as a \e case label
        blanktoken     ///< For anonymous types
    };

    /// \brief Strategies for displaying namespace tokens
    enum namespace_strategy {
        MINIMAL_NAMESPACES = 0, ///< (default) Print just enough namespace info to fully resolve symbol
        NO_NAMESPACES = 1,      ///< Never print namespace information
        ALL_NAMESPACES = 2      ///< Always print all namespace information
    };

    /// \brief An entry on the reverse polish notation (RPN) stack
    struct ReversePolish {
        const OpToken* tok; ///< The operator token
        int4 visited;       ///< The current stage of printing for the operator
        bool paren;         ///< True if parentheses are required
        const PcodeOp* op;  ///< The PcodeOp associated with the operator token
        int4 id;            ///< The id of the token group which \b this belongs to
        mutable int4 id2;   ///< The id of the token group \b this surrounds (for surround operator tokens)
    };

    /// \brief A pending data-flow node; waiting to be placed on the reverse polish notation stack
    ///
    /// This holds an \e implied Varnode in the data-flow graph, which prints as the expression producing
    /// the value in the Varnode.
    struct NodePending {
        const Varnode* vn; ///< The implied Varnode
        const PcodeOp* op; ///< The single operator consuming value from the implied Varnode
        uint4 vnmod;       ///< Printing modifications to enforce on the expression
        Datatype* cppCastTarget; ///< Optional C++ conversion around this expression

        /// \brief Construct a pending data-flow node
        NodePending(const Varnode* v, const PcodeOp* o, uint4 m, Datatype* castTarget = (Datatype*)0) {
            vn = v;
            op = o;
            vnmod = m;
            cppCastTarget = castTarget;
        }
    };

    /// \brief A single non-operator token emitted by the decompiler
    ///
    /// These play the role of variable tokens on the RPN stack with the operator tokens.
    /// The term \e variable has a broader meaning than just a Varnode. An Atom can also be a data-type
    /// name, a function name, or a structure field etc.
    struct Atom {
        const string& name;                     ///< The actual printed characters of the token
        tagtype type;                           ///< The type of Atom
        EmitMarkup::syntax_highlight highlight; ///< The type of highlighting to use when emitting the token
        const PcodeOp* op;                      ///< A p-code operation associated with the token
        union {
            const Varnode* vn;  ///< A Varnode associated with the token
            const Funcdata* fd; ///< A function associated with the token
            const Datatype* ct; ///< A type associated with the token
            uintb intValue;     ///< An integer value associated with the token
        } ptr_second;           ///< Other meta-data associated with the token
        int4 offset;            ///< The offset (within the parent structure) for a \e field token

        /// \brief Construct a token with no associated data-flow annotations
        Atom(const string& nm, tagtype t, EmitMarkup::syntax_highlight hl) : name(nm) {
            type = t;
            highlight = hl;
        }

        /// \brief Construct a token for a data-type name
        Atom(const string& nm, tagtype t, EmitMarkup::syntax_highlight hl, const Datatype* c) : name(nm) {
            type = t;
            highlight = hl;
            ptr_second.ct = c;
        }

        /// \brief Construct a token for a field name
        Atom(const string& nm, tagtype t, EmitMarkup::syntax_highlight hl, const Datatype* c, int4 off,
             const PcodeOp* o)
            : name(nm) {
            type = t;
            highlight = hl;
            ptr_second.ct = c;
            offset = off;
            op = o;
        }

        /// \brief Construct a token with an associated PcodeOp
        Atom(const string& nm, tagtype t, EmitMarkup::syntax_highlight hl, const PcodeOp* o) : name(nm) {
            type = t;
            highlight = hl;
            op = o;
        }

        /// \brief Construct a token with an associated PcodeOp and Varnode
        Atom(const string& nm, tagtype t, EmitMarkup::syntax_highlight hl, const PcodeOp* o, const Varnode* v)
            : name(nm) {
            type = t;
            highlight = hl;
            ptr_second.vn = v;
            op = o;
        }

        /// \brief Construct a token for a function name
        Atom(const string& nm, tagtype t, EmitMarkup::syntax_highlight hl, const PcodeOp* o, const Funcdata* f)
            : name(nm) {
            type = t;
            highlight = hl;
            op = o;
            ptr_second.fd = f;
        }

        /// \brief Construct a token with an associated PcodeOp, Varnode, and constant value
        Atom(const string& nm, tagtype t, EmitMarkup::syntax_highlight hl, const PcodeOp* o, const Varnode* v,
             uintb intValue)
            : name(nm) {
            type = t;
            highlight = hl;
            if (t == casetoken)
                ptr_second.intValue = intValue;
            else
                ptr_second.vn = v;
            op = o;
        }
    };

private:
    string name;                     ///< The name of the high-level language
    vector<uint4> modstack;          ///< Printing modification stack
    vector<const Scope*> scopestack; ///< The symbol scope stack
    vector<ReversePolish> revpol;    ///< The Reverse Polish Notation (RPN) token stack
    vector<NodePending> nodepend;    ///< Data-flow nodes waiting to be pushed onto the RPN stack
    int4 pending;                    ///< Number of data-flow nodes waiting to be pushed
    int4 line_commentindent;         ///< Number of characters a comment line should be indented
    string commentstart;             ///< Delimiter characters for the start of a comment
    string commentend;               ///< Delimiter characters (if any) for the end of a comment
protected:
    Architecture* glb;                   ///< The Architecture owning the language emitter
    const Scope* curscope;               ///< The current symbol scope
    CastStrategy* castStrategy;          ///< The strategy for emitting explicit \e case operations
    Emit* emit;                          ///< The low-level token emitter
    uint4 mods;                          ///< Currently active printing modifications
    uint4 instr_comment_type;            ///< Type of instruction comments to display
    uint4 head_comment_type;             ///< Type of header comments to display
    namespace_strategy namespc_strategy; ///< How should namespace tokens be displayed
#ifdef CPUI_DEBUG
    bool isStackEmpty(void) const {
        return (nodepend.empty() && revpol.empty());
    } ///< Return \b true if the RPN stack is empty
    bool isModStackEmpty(void) const {
        return modstack.empty();
    } ///< Return \b true if the printing modification stack is empty
#endif
    // Routines that are probably consistent across languages
    bool isSet(uint4 m) const {
        return ((mods & m) != 0);
    } ///< Is the given printing modification active
    void pushScope(const Scope* sc) {
        scopestack.push_back(sc);
        curscope = sc;
    } ///< Push a new symbol scope
    void popScope(void); ///< Pop to the previous symbol scope
    void pushMod(void) {
        modstack.push_back(mods);
    } ///< Push current printing modifications to the stack
    void popMod(void) {
        mods = modstack.back();
        modstack.pop_back();
    } ///< Pop to the previous printing modifications
    void setMod(uint4 m) {
        mods |= m;
    } ///< Activate the given printing modification
    void unsetMod(uint4 m) {
        mods &= ~m;
    } ///< Deactivate the given printing modification
    void pushOp(const OpToken* tok, const PcodeOp* op); ///< Push an operator token onto the RPN stack
    void pushAtom(const Atom& atom);                    ///< Push a variable token onto the RPN stack
    void pushVn(const Varnode* vn, const PcodeOp* op,
                uint4 m); ///< Push an expression rooted at a Varnode onto the RPN stack
    void queueVnWithCppCast(const Varnode* vn, const PcodeOp* op, uint4 m,
                            Datatype* castTarget); ///< Queue a typed C++ conversion around a Varnode expression
    virtual void pushCastedVn(Datatype* castTarget, const Varnode* vn, const PcodeOp* op,
                              uint4 m); ///< Push a queued C++ conversion while resolving pending expressions
    void pushVnExplicit(const Varnode* vn, const PcodeOp* op); ///< Push an explicit variable onto the RPN stack
    void pushSymbolDetail(const Varnode* vn, const PcodeOp* op,
                          bool isRead); ///< Push symbol name with adornments matching given Varnode

    bool parentheses(
        const OpToken* op2); ///< Determine if the given token should be emitted in its own parenthetic expression
    void emitOp(const ReversePolish& entry);        ///< Send an operator token from the RPN to the emitter
    void emitAtom(const Atom& atom);                ///< Send an variable token from the RPN to the emitter
    static bool unicodeNeedsEscape(int4 codepoint); ///< Determine if the given codepoint needs to be escaped
    bool escapeCharacterData(ostream& s, const uint1* buf, int4 count, int4 charsize, bool bigend) const;
    void recurse(void);                                   ///< Emit from the RPN stack as much as possible
    void opBinary(const OpToken* tok, const PcodeOp* op); ///< Push a binary operator onto the RPN stack
    void opUnary(const OpToken* tok, const PcodeOp* op);  ///< Push a unary operator onto the RPN stack
    int4 getPending(void) const {
        return pending;
    } ///< Get the number of pending nodes yet to be put on the RPN stack
    void resetDefaultsInternal(void); ///< Reset options to default for PrintLanguage

    /// \brief Print a single unicode character as a \e character \e constant for the high-level language
    ///
    /// For most languages, this prints the character surrounded by single quotes.
    /// \param s is the output stream
    /// \param onechar is the unicode code point of the character to print
    virtual void printUnicode(ostream& s, int4 onechar) const = 0;

    /// \brief Push a data-type name onto the RPN expression stack.
    ///
    /// The data-type is generally emitted as if for a cast.
    /// \param ct is the data-type to push
    virtual void pushType(const Datatype* ct) = 0;

    /// \brief Push a constant onto the RPN stack.
    ///
    /// The value is ultimately emitted based on its data-type and other associated mark-up
    /// \param val is the value of the constant
    /// \param ct is the data-type of the constant
    /// \param tag is the type of token associated with the constant
    /// \param vn is the Varnode holding the constant (may be null)
    /// \param op is the PcodeOp using the constant (may be null)
    /// \param displayFormat is the default display format to use (may be 0)
    virtual void pushConstant(uintb val, const Datatype* ct, tagtype tag, const Varnode* vn, const PcodeOp* op,
                              uint4 displayFormat) = 0;

    /// \brief Push a constant marked up by and EquateSymbol onto the RPN stack
    ///
    /// The equate may substitute a name or force a conversion for the constant
    /// \param val is the value of the constant
    /// \param sz is the number of bytes to use for the encoding
    /// \param sym is the EquateSymbol that marks up the constant
    /// \param vn is the Varnode holding the constant (may be null)
    /// \param op is the PcodeOp using the constant (may be null)
    virtual bool pushEquate(uintb val, int4 sz, const EquateSymbol* sym, const Varnode* vn, const PcodeOp* op) = 0;

    /// \brief Push an address which is not in the normal data-flow.
    ///
    /// The given Varnode is treated as an address, which may or may not have a symbol name.
    /// \param vn is the annotation Varnode
    /// \param op is the PcodeOp which takes the annotation as input
    virtual void pushAnnotation(const Varnode* vn, const PcodeOp* op) = 0;

    /// \brief Push a specific Symbol onto the RPN stack
    ///
    /// \param sym is the given Symbol
    /// \param vn is the Varnode holding the Symbol value
    /// \param op is a PcodeOp associated with the Varnode
    virtual void pushSymbol(const Symbol* sym, const Varnode* vn, const PcodeOp* op) = 0;

    /// \brief Push an address as a substitute for a Symbol onto the RPN stack
    ///
    /// If there is no Symbol or other name source for an explicit variable,
    /// this method is used to print something to represent the variable based on its storage address.
    /// \param addr is the storage address
    /// \param vn is the Varnode representing the variable (if present)
    /// \param op is a PcodeOp associated with the variable
    virtual void pushUnnamedLocation(const Address& addr, const Varnode* vn, const PcodeOp* op) = 0;

    /// \brief Push a variable that represents only part of a symbol onto the RPN stack
    ///
    /// Generally \e member syntax specifying a field within a structure gets emitted.
    /// Nested structures may result in multiple fields being emitted to get to the final size.
    /// If the final size requires truncating a data-type that is not a structure, this method
    /// can optionally emit a final cast to represent the truncation, otherwise an artificial
    /// field representing the truncation is emitted. Any \e union encountered is resolved using
    /// the given PcodeOp and slot.
    /// \param sym is the root Symbol
    /// \param off is the byte offset, within the Symbol, of the partial variable
    /// \param sz is the number of bytes in the partial variable
    /// \param vn is the Varnode holding the partial value
    /// \param op is a PcodeOp associate with the Varnode
    /// \param slot is the slot to use (relative to \b op) for any data-type requiring resolution
    /// \param allowCast is \b true if a final truncation should be printed as a cast
    virtual void pushPartialSymbol(const Symbol* sym, int4 off, int4 sz, const Varnode* vn, const PcodeOp* op,
                                   int4 slot, bool allowCast) = 0;

    /// \brief Push an identifier for a variable that mismatches with its Symbol
    ///
    /// This happens when a Varnode overlaps, but is not contained by a Symbol.
    /// This most commonly happens when the size of a Symbol is unknown
    /// \param sym is the overlapped symbol
    /// \param off is the byte offset of the variable relative to the symbol
    /// \param sz is the size of the variable in bytes
    /// \param vn is the Varnode representing the variable
    /// \param op is a PcodeOp associated with the Varnode
    virtual void pushMismatchSymbol(const Symbol* sym, int4 off, int4 sz, const Varnode* vn, const PcodeOp* op) = 0;

    /// \brief Push the implied field of a given Varnode as an object member extraction operation
    ///
    /// If a Varnode is \e implied and has a \e union data-type, the particular read of the varnode
    /// may correspond to a particular field that needs to get printed as a token, even though the
    /// Varnode itself is printed directly.  This method pushes the field name token.
    /// \param vn is the given Varnode
    /// \param op is the particular PcodeOp reading the Varnode
    virtual void pushImpliedField(const Varnode* vn, const PcodeOp* op) = 0;

    virtual void emitLineComment(int4 indent, const Comment* comm); ///< Emit a comment line

    /// \brief Emit a variable declaration
    ///
    /// This can be part of a full a statement, or just the declaration of a function parameter
    /// \param sym is the Symbol to be declared
    virtual void emitVarDecl(const Symbol* sym) = 0;

    /// \brief Emit a variable declaration statement
    ///
    /// \param sym is the Symbol to be declared
    virtual void emitVarDeclStatement(const Symbol* sym) = 0;

    /// \brief Emit all the variable declarations for a given scope
    ///
    /// A subset of all variables can be declared by specifying a category,
    /// 0 for parameters, -1 for everything.
    /// \param symScope is the given Scope
    /// \param cat is the category of variable to declare
    virtual bool emitScopeVarDecls(const Scope* symScope, int4 cat) = 0;

    /// \brief Emit a full expression
    ///
    /// This can be an assignment statement, if the given PcodeOp has an output Varnode,
    /// or it can be a statement with no left-hand side.
    /// \param op is the given PcodeOp performing the final operation of the expression
    virtual void emitExpression(const PcodeOp* op) = 0;

    /// \brief Emit a call as a \e constructor expression
    ///
    /// Use language specific constructor syntax to represent the CALL.
    /// \param op is the CALL op
    virtual void emitConstructor(const PcodeOp* op) = 0;

    /// \brief Emit STORE to a bit field
    ///
    /// Printing for the sequence: `STORE( ptr, INSERT( LOAD(ptr), val, #pos, #sz ) )`
    /// \param op is the STORE
    virtual void emitBitFieldStore(const PcodeOp* op) = 0;

    /// \brief Emit expression writing to a bitfield
    ///
    /// Printing for an expression rooted at INSERT
    /// \param op is the INSERT
    virtual void emitBitFieldExpression(const PcodeOp* op) = 0;

    /// \brief Emit a function declaration
    ///
    /// This prints the formal defining prototype for a function.
    /// \param fd is the Funcdata object representing the function to be emitted
    virtual void emitFunctionDeclaration(const Funcdata* fd) = 0;

    /// \brief Check whether a given boolean Varnode can be printed in negated form.
    ///
    /// In many situations a boolean value can be inverted by flipping the operator
    /// token producing it to a complementary token.
    /// \param vn is the given boolean Varnode
    /// \return \b true if the value can be easily inverted
    virtual bool checkPrintNegation(const Varnode* vn) = 0;

public:
    PrintLanguage(Architecture* g, const string& nm); ///< Constructor
    virtual ~PrintLanguage(void);                     ///< Destructor
    const string& getName(void) const {
        return name;
    } ///< Get the language name
    CastStrategy* getCastStrategy(void) const {
        return castStrategy;
    } ///< Get the casting strategy for the language
    ostream* getOutputStream(void) const {
        return emit->getOutputStream();
    } ///< Get the output stream being emitted to
    void setOutputStream(ostream* t) {
        emit->setOutputStream(t);
    } ///< Set the output stream to emit to
    void setMaxLineSize(int4 mls) {
        emit->setMaxLineSize(mls);
    } ///< Set the maximum number of characters per line
    void setIndentIncrement(int4 inc) {
        emit->setIndentIncrement(inc);
    } ///< Set the number of characters to indent per level of code nesting
    void setLineCommentIndent(int4 val); ///< Set the number of characters to indent comment lines
    void setCommentDelimeter(const string& start, const string& stop,
                             bool usecommentfill); ///< Establish comment delimiters for the language
    uint4 getInstructionComment(void) const {
        return instr_comment_type;
    } ///< Get the type of comments suitable within the body of a function
    void setInstructionComment(uint4 val) {
        instr_comment_type = val;
    } ///< Set the type of comments suitable within the body of a function
    void setNamespaceStrategy(namespace_strategy strat) {
        namespc_strategy = strat;
    } ///< Set how namespace tokens are displayed
    uint4 getHeaderComment(void) const {
        return head_comment_type;
    } ///< Get the type of comments suitable for a function header
    void setHeaderComment(uint4 val) {
        head_comment_type = val;
    } ///< Set the type of comments suitable for a function header
    bool emitsMarkup(void) const {
        return emit->emitsMarkup();
    } ///< Does the low-level emitter, emit markup
    void setMarkup(bool val) {
        emit->setMarkup(val);
    } ///< Turn on/off mark-up in emitted output
    void setPackedOutput(bool val); ///< Turn on/off packed output
    void setFlat(bool val);         ///< Set whether nesting code structure should be emitted

    virtual void initializeFromArchitecture(void) = 0; ///< Initialize architecture specific aspects of printer
    virtual void adjustTypeOperators(void) = 0;        ///< Set basic data-type information for p-code operators
    virtual void resetDefaults(void);                  ///< Set printing options to their default value
    virtual void clear(void);                          ///< Clear the RPN stack and the low-level emitter
    virtual void setIntegerFormat(const string& nm);   ///< Set the default integer format

    /// \brief Set the way comments are displayed in decompiler output
    ///
    /// This method can either be provided a formal name or a \e sample of the initial delimiter,
    /// then it will choose from among the schemes it knows
    /// \param nm is the configuration description
    virtual void setCommentStyle(const string& nm) = 0;

    /// \brief Emit definitions of data-types
    ///
    /// \param typegrp is the container for the data-types that should be defined
    virtual void docTypeDefinitions(const TypeFactory* typegrp) = 0;

    /// \brief Emit declarations of global variables
    virtual void docAllGlobals(void) = 0;

    /// \brief Emit the declaration for a single (global) Symbol
    ///
    /// \param sym is the Symbol to declare
    virtual void docSingleGlobal(const Symbol* sym) = 0;

    /// \brief Emit the declaration (and body) of a function
    ///
    /// \param fd is the function to emit
    virtual void docFunction(const Funcdata* fd) = 0;

    virtual void emitBlockBasic(const BlockBasic* bb) = 0;         ///< Emit statements in a basic block
    virtual void emitBlockGraph(const BlockGraph* bl) = 0;         ///< Emit (an unspecified) list of blocks
    virtual void emitBlockCopy(const BlockCopy* bl) = 0;           ///< Emit a basic block (with any labels)
    virtual void emitBlockGoto(const BlockGoto* bl) = 0;           ///< Emit a block ending with a goto statement
    virtual void emitBlockLs(const BlockList* bl) = 0;             ///< Emit a sequence of blocks
    virtual void emitBlockCondition(const BlockCondition* bl) = 0; ///< Emit a conditional statement
    virtual void emitBlockIf(const BlockIf* bl) = 0;               ///< Emit an if/else style construct
    virtual void emitBlockWhileDo(const BlockWhileDo* bl) = 0;     ///< Emit a loop structure, check at top
    virtual void emitBlockDoWhile(const BlockDoWhile* bl) = 0;     ///< Emit a loop structure, check at bottom
    virtual void emitBlockInfLoop(const BlockInfLoop* bl) = 0;     ///< Emit an infinite loop structure
    virtual void emitBlockSwitch(const BlockSwitch* bl) = 0;       ///< Emit a switch structure

    virtual void opCopy(const PcodeOp* op) = 0;                           ///< Emit a COPY operator
    virtual void opLoad(const PcodeOp* op) = 0;                           ///< Emit a LOAD operator
    virtual void opStore(const PcodeOp* op) = 0;                          ///< Emit a STORE operator
    virtual void opBranch(const PcodeOp* op) = 0;                         ///< Emit a BRANCH operator
    virtual void opCbranch(const PcodeOp* op) = 0;                        ///< Emit a CBRANCH operator
    virtual void opBranchind(const PcodeOp* op) = 0;                      ///< Emit a BRANCHIND operator
    virtual void opCall(const PcodeOp* op) = 0;                           ///< Emit a CALL operator
    virtual void opCallind(const PcodeOp* op) = 0;                        ///< Emit a CALLIND operator
    virtual void opCallother(const PcodeOp* op) = 0;                      ///< Emit a CALLOTHER operator
    virtual void opConstructor(const PcodeOp* op, bool withNew) = 0;      ///< Emit an operator constructing an object
    virtual void opReturn(const PcodeOp* op) = 0;                         ///< Emit a RETURN operator
    virtual void opIntEqual(const PcodeOp* op) = 0;                       ///< Emit a INT_EQUAL operator
    virtual void opIntNotEqual(const PcodeOp* op) = 0;                    ///< Emit a INT_NOTEQUAL operator
    virtual void opIntSless(const PcodeOp* op) = 0;                       ///< Emit a INT_SLESS operator
    virtual void opIntSlessEqual(const PcodeOp* op) = 0;                  ///< Emit a INT_SLESSEQUAL operator
    virtual void opIntLess(const PcodeOp* op) = 0;                        ///< Emit a INT_LESS operator
    virtual void opIntLessEqual(const PcodeOp* op) = 0;                   ///< Emit a INT_LESSEQUAL operator
    virtual void opIntZext(const PcodeOp* op, const PcodeOp* readOp) = 0; ///< Emit a INT_ZEXT operator
    virtual void opIntSext(const PcodeOp* op, const PcodeOp* readOp) = 0; ///< Emit a INT_SEXT operator
    virtual void opIntAdd(const PcodeOp* op) = 0;                         ///< Emit a INT_ADD operator
    virtual void opIntSub(const PcodeOp* op) = 0;                         ///< Emit a INT_SUB operator
    virtual void opIntCarry(const PcodeOp* op) = 0;                       ///< Emit a INT_CARRY operator
    virtual void opIntScarry(const PcodeOp* op) = 0;                      ///< Emit a INT_SCARRY operator
    virtual void opIntSborrow(const PcodeOp* op) = 0;                     ///< Emit a INT_SBORROW operator
    virtual void opInt2Comp(const PcodeOp* op) = 0;                       ///< Emit a INT_2COMP operator
    virtual void opIntNegate(const PcodeOp* op) = 0;                      ///< Emit a INT_NEGATE operator
    virtual void opIntXor(const PcodeOp* op) = 0;                         ///< Emit a INT_XOR operator
    virtual void opIntAnd(const PcodeOp* op) = 0;                         ///< Emit a INT_AND operator
    virtual void opIntOr(const PcodeOp* op) = 0;                          ///< Emit a INT_OR operator
    virtual void opIntLeft(const PcodeOp* op) = 0;                        ///< Emit a INT_LEFT operator
    virtual void opIntRight(const PcodeOp* op) = 0;                       ///< Emit a INT_RIGHT operator
    virtual void opIntSright(const PcodeOp* op) = 0;                      ///< Emit a INT_SRIGHT operator
    virtual void opIntMult(const PcodeOp* op) = 0;                        ///< Emit a INT_MULT operator
    virtual void opIntDiv(const PcodeOp* op) = 0;                         ///< Emit a INT_DIV operator
    virtual void opIntSdiv(const PcodeOp* op) = 0;                        ///< Emit a INT_SDIV operator
    virtual void opIntRem(const PcodeOp* op) = 0;                         ///< Emit a INT_REM operator
    virtual void opIntSrem(const PcodeOp* op) = 0;                        ///< Emit a INT_SREM operator
    virtual void opBoolNegate(const PcodeOp* op) = 0;                     ///< Emit a BOOL_NEGATE operator
    virtual void opBoolXor(const PcodeOp* op) = 0;                        ///< Emit a BOOL_XOR operator
    virtual void opBoolAnd(const PcodeOp* op) = 0;                        ///< Emit a BOOL_AND operator
    virtual void opBoolOr(const PcodeOp* op) = 0;                         ///< Emit a BOOL_OR operator
    virtual void opFloatEqual(const PcodeOp* op) = 0;                     ///< Emit a FLOAT_EQUAL operator
    virtual void opFloatNotEqual(const PcodeOp* op) = 0;                  ///< Emit a FLOAT_NOTEQUAL operator
    virtual void opFloatLess(const PcodeOp* op) = 0;                      ///< Emit a FLOAT_LESS operator
    virtual void opFloatLessEqual(const PcodeOp* op) = 0;                 ///< Emit a FLOAT_LESSEQUAL operator
    virtual void opFloatNan(const PcodeOp* op) = 0;                       ///< Emit a FLOAT_NAN operator
    virtual void opFloatAdd(const PcodeOp* op) = 0;                       ///< Emit a FLOAT_ADD operator
    virtual void opFloatDiv(const PcodeOp* op) = 0;                       ///< Emit a FLOAT_DIV operator
    virtual void opFloatMult(const PcodeOp* op) = 0;                      ///< Emit a FLOAT_MULT operator
    virtual void opFloatSub(const PcodeOp* op) = 0;                       ///< Emit a FLOAT_SUB operator
    virtual void opFloatNeg(const PcodeOp* op) = 0;                       ///< Emit a FLOAT_NEG operator
    virtual void opFloatAbs(const PcodeOp* op) = 0;                       ///< Emit a FLOAT_ABS operator
    virtual void opFloatSqrt(const PcodeOp* op) = 0;                      ///< Emit a FLOAT_SQRT operator
    virtual void opFloatInt2Float(const PcodeOp* op) = 0;                 ///< Emit a FLOAT_INT2FLOAT operator
    virtual void opFloatFloat2Float(const PcodeOp* op) = 0;               ///< Emit a FLOAT_FLOAT2FLOAT operator
    virtual void opFloatTrunc(const PcodeOp* op) = 0;                     ///< Emit a FLOAT_TRUNC operator
    virtual void opFloatCeil(const PcodeOp* op) = 0;                      ///< Emit a FLOAT_CEIL operator
    virtual void opFloatFloor(const PcodeOp* op) = 0;                     ///< Emit a FLOAT_FLOOR operator
    virtual void opFloatRound(const PcodeOp* op) = 0;                     ///< Emit a FLOAT_ROUND operator
    virtual void opMultiequal(const PcodeOp* op) = 0;                     ///< Emit a MULTIEQUAL operator
    virtual void opIndirect(const PcodeOp* op) = 0;                       ///< Emit a INDIRECT operator
    virtual void opPiece(const PcodeOp* op) = 0;                          ///< Emit a PIECE operator
    virtual void opSubpiece(const PcodeOp* op) = 0;                       ///< Emit a SUBPIECE operator
    virtual void opCast(const PcodeOp* op) = 0;                           ///< Emit a CAST operator
    virtual void opPtradd(const PcodeOp* op) = 0;                         ///< Emit a PTRADD operator
    virtual void opPtrsub(const PcodeOp* op) = 0;                         ///< Emit a PTRSUB operator
    virtual void opSegmentOp(const PcodeOp* op) = 0;                      ///< Emit a SEGMENTOP operator
    virtual void opCpoolRefOp(const PcodeOp* op) = 0;                     ///< Emit a CPOOLREF operator
    virtual void opNewOp(const PcodeOp* op) = 0;                          ///< Emit a NEW operator
    virtual void opInsertOp(const PcodeOp* op) = 0;                       ///< Emit an INSERT operator
    virtual void opZpullOp(const PcodeOp* op) = 0;                        ///< Emit a ZPULL operator
    virtual void opPopcountOp(const PcodeOp* op) = 0;                     ///< Emit a POPCOUNT operator
    virtual void opLzcountOp(const PcodeOp* op) = 0;                      ///< Emit a LZCOUNT operator
    virtual void opSpullOp(const PcodeOp* op) = 0;                        ///< Emit an SPULL operator
    virtual string unnamedField(int4 off, int4 size);                     ///< Generate an artificial field name
    virtual string getScopeDelimiter(void) const = 0; ///< Return the character string used to separate scope names

    static int4 mostNaturalBase(uintb val);          ///< Determine the most natural base for an integer
    static void formatBinary(ostream& s, uintb val); ///< Print a number in binary form
};

} // namespace ghidra
