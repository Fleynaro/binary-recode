"""Inspect the installed analyzer registry to explain which duplicate-name analyzers Ghidra activates."""

import pyghidra


def main() -> None:
    """Start PyGhidra and print both Shared Return Calls registrations.

    The output gives the registered Java class, queue type, and priority for
    each duplicate-name analyzer before any program-specific options are set.
    """
    pyghidra.start()

    from ghidra.app.services import Analyzer
    from ghidra.util.classfinder import ClassSearcher

    for analyzer in ClassSearcher.getInstances(Analyzer.class_):
        if analyzer.getName() == "Shared Return Calls":
            print(
                "name={} class={} type={} priority={}".format(
                    analyzer.getName(),
                    analyzer.getClass().getName(),
                    analyzer.getAnalysisType().getName(),
                    analyzer.getPriority().priority(),
                )
            )


if __name__ == "__main__":
    main()
