"""Query Ghidra 12.3 demangle(), not demangleType(), for nested global-template symbols."""

import os

import pyghidra

pyghidra.start(install_dir=os.environ["GHIDRA_INSTALL_DIR"])

from mdemangler import MDMangGhidra


def main():
    """Print strict-mode parser results for the exact failing global-data symbol and candidate invalid inputs."""
    symbols = (
        "?Ti@@3V?$Tc@V?$Tb@H@@A",
        "?Ti@@3V?$Tc@V?$Tb@H@@@@A",
        "?Ti@@3V?$Tc@V?$Tb@H@@1@@A",
        "?Ti@@3V?$Tc@V?$Tb@H@@Z",
        "?Ti@@3V?$Tc@V?$Tb@Q@@@A",
    )
    for mangled in symbols:
        demangler = MDMangGhidra()
        demangler.setMangledSymbol(mangled)
        demangler.setErrorOnRemainingChars(True)
        try:
            parsed = demangler.demangle()
            print("GHIDRA_SYMBOL_RESULT|{}|{}".format(mangled, parsed.toString() if parsed is not None else "null"))
        except Exception as error:
            print("GHIDRA_SYMBOL_ERROR|{}|{}|{}".format(mangled, type(error).__name__, error))


main()
