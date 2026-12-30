python
# This Python code was written by a Google LLM.
import gdb

def format_symbol_value(sym, frame):
    val = sym.value(frame)
    typ = val.type.strip_typedefs()

    if typ.code == gdb.TYPE_CODE_PTR:
        target_type = typ.target().strip_typedefs()
        if target_type.code not in (gdb.TYPE_CODE_VOID, gdb.TYPE_CODE_FUNC):
            try:
                if int(val) == 0:
                    return f"{sym.name} = NULL"
                return f"{sym.name} = {val} -> {val.dereference()}"
            except gdb.error as e:
                return f"{sym.name} = {val} -> <unreadable: {e}>"

    return f"{sym.name} = {val}"


def try_get_string_prefix(ptr_type) -> str | None:
    """Return the C string literal prefix, or None if not a string pointer."""

    # Remove const/volatile/restrict qualifiers, preserving typedefs.
    target = ptr_type.target().unqualified()
    name = target.name

    if name == "char":
        return ""

    if name in ("wchar_t", "__wchar_t"):
        return "L"

    if name == "char8_t":
        return "u8"

    if name == "char16_t":
        return "u"

    if name == "char32_t":
        return "U"

    return None


def format_gdb_val(val, depth=0, max_depth=3, visited=None):
    if visited is None:
        visited = set()

    # Strip typedefs and const/volatile qualifiers to inspect the underlying type
    val_type = val.type.strip_typedefs()

    # 1. Handle Pointers
    if val_type.code == gdb.TYPE_CODE_PTR:
        addr = int(val)

        if addr == 0:
            return "NULL"

        nullable_prefix: str | None = try_get_string_prefix(val.type)
        if nullable_prefix is not None:
            try:
                val_str: str = val.string(errors="backslashreplace")
                return f'0x{addr:x}: {nullable_prefix}"{val_str}"'
            except (gdb.error, UnicodeError):
                return f"0x{addr:x}: <unreadable string>"

        # Prevent infinite recursion on circular structs or deep trees
        if depth >= max_depth or addr in visited:
            return f"0x{addr:x}: ..."

        target_type = val_type.target().strip_typedefs()

        # Dereference non-void pointers
        if target_type.code != gdb.TYPE_CODE_VOID:
            try:
                visited.add(addr)
                deref_val = val.dereference()
                inner = format_gdb_val(deref_val, depth + 1, max_depth, visited)
                return f"0x{addr:x}: {inner}"
            except gdb.error:
                return f"0x{addr:x}: <invalid memory>"

    # 2. Handle Structs and Classes
    if val_type.code == gdb.TYPE_CODE_STRUCT:
        if depth >= max_depth:
            return "{...}"
        
        lines = []
        
        for field in val_type.fields():
            # Skip static class members or artificial fields
            if not hasattr(field, "bitpos"):
                continue
            name = field.name or "<anonymous>"
            try:
                field_val = val[field]
                formatted_field = format_gdb_val(field_val, depth + 1, max_depth, visited)
                lines.append(f"{name} = {formatted_field}")
            except gdb.error as e:
                lines.append(f"{name} = <error: {e}>")
                
        return "{" + ", ".join(lines) + "}"

    # 3. Fallback for primitives, arrays, enums, etc.
    return str(val)


class PrettyArgs(gdb.Command):
    """Print function arguments and automatically dereference pointers."""
    def __init__(self):
        super(PrettyArgs, self).__init__("pargs", gdb.COMMAND_STACK)

    def invoke(self, arg, from_tty):
        frame = gdb.selected_frame()
        try:
            block = frame.block()
        except RuntimeError:
            print("No debug symbol block found for current frame.")
            return

        # Walk up blocks until we reach the function block
        while block and not block.function:
            block = block.superblock

        if not block:
            print("No function block found.")
            return

        found = False
        for sym in block:
            if sym.is_argument:
                found = True
                try:
                    #print(format_symbol_value(sym, frame))

                    val = sym.value(frame)
                    formatted = format_gdb_val(val, depth=0)
                    print(f"{sym.name} = {formatted}")
                except gdb.error as e:
                    print(f"{sym.name} = <unavailable: {e}>")

        if not found:
            print("No arguments.")


class PrettyLocals(gdb.Command):
    """Print local variables in the current scope and dereference pointers."""
    def __init__(self):
        super(PrettyLocals, self).__init__("plocals", gdb.COMMAND_STACK)

    def invoke(self, arg, from_tty):
        frame = gdb.selected_frame()
        try:
            block = frame.block()
        except RuntimeError:
            print("No debug symbol block found for current frame.")
            return

        seen = set()
        found = False

        # Walk from the innermost active scope up to the function block
        while block:
            for sym in block:
                if sym.is_variable and not sym.is_argument and sym.name not in seen:
                    seen.add(sym.name)
                    found = True
                    try:
                        #print(format_symbol_value(sym, frame))

                        val = sym.value(frame)
                        formatted = format_gdb_val(val, depth=0)
                        print(f"{sym.name} = {formatted}")
                    except gdb.error as e:
                        print(f"{sym.name} = <unavailable: {e}>")

            if block.function:
                break
            block = block.superblock

        if not found:
            print("No locals.")

class PrettyBacktrace(gdb.Command):
    """Print a customized stack trace."""
    def __init__(self):
        super(PrettyBacktrace, self).__init__("pbt", gdb.COMMAND_STACK)

    def invoke(self, arg, from_tty):
        frame = gdb.newest_frame()
        depth = 0
        while frame is not None:
            sal = frame.find_sal()
            func = frame.name() or "??"
            filename = sal.symtab.filename if sal.symtab else "??"
            line = sal.line if sal.symtab else 0
            
            print(f"#{depth:<2} {func} at {filename}:{line} (pc={hex(frame.pc())})")
            frame = frame.older()
            depth += 1


PrettyArgs()
PrettyLocals()
PrettyBacktrace()

class LocalsWindow:
    def __init__(self, tui_window):
        self.tui_window = tui_window
        self.tui_window.title = "Args & Locals"
        gdb.events.stop.connect(self.render)
        gdb.events.before_prompt.connect(self.render)

    def render(self, event=None):
        if not self.tui_window.is_valid():
            return
        try:
            out_a = gdb.execute("pargs", to_string=True)
            out_b = gdb.execute("plocals", to_string=True)
            out_c = gdb.execute("pbt", to_string=True)
            out = "== Args =================================\n" + out_a \
                + "== Locals ===============================\n" + out_b \
                + "== Stack Trace ==========================\n" + out_c
        except gdb.error as e:
            out = str(e)
        self.tui_window.write(out, True)

    def close(self):
        gdb.events.stop.disconnect(self.render)
        gdb.events.before_prompt.disconnect(self.render)

gdb.register_window_type("locals", LocalsWindow)
end

# Must run this command first in a separate terminal:
# $ wine Z:/usr/share/win64/gdbserver.exe --multi localhost:12345
target extended-remote localhost:12345

set print elements 0

show auto-load
info auto-load

# Now you can include 'locals' in a custom layout:
tui new-layout src_locals src 1 locals 1 cmd 1
layout src_locals

# Disable TUI mouse capture if you prefer normal terminal text selection
# (Leave 'on' if you want mouse-wheel scrolling in windows)
set tui mouse-events off

# Prevent this annoying message on start-up:
# "--Type <RET> for more, q to quit, c to continue without paging--"
set pagination off

