// symbols.tsv의 이름을 프로그램에 붙인다. 인자: <symbols.tsv>
//@category DKS
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.Function;
import ghidra.program.model.symbol.SourceType;
import java.nio.file.*;

public class ApplySymbols extends GhidraScript {
    static final int LOAD_SEG = 0x1000, DATA_SEG = 0x39b2;

    @Override
    public void run() throws Exception {
        SegmentedAddressSpace sp =
            (SegmentedAddressSpace) currentProgram.getAddressFactory().getDefaultAddressSpace();
        int ok = 0, bad = 0;
        for (String line : Files.readAllLines(Paths.get(getScriptArgs()[0]))) {
            String[] p = line.split("\t");
            int seg = Integer.parseInt(p[1]), off = Integer.parseInt(p[2]);
            Address a = sp.getAddress(seg + LOAD_SEG, off);
            try {
                if (!currentProgram.getMemory().contains(a)) throw new Exception("메모리 밖");
                if (seg == 0 || seg == DATA_SEG) {
                    createLabel(a, p[0], true, SourceType.IMPORTED);
                } else {
                    disassemble(a);
                    Function f = getFunctionAt(a);
                    if (f == null) f = createFunction(a, p[0]);
                    f.setName(p[0], SourceType.IMPORTED);
                }
                ok++;
            } catch (Exception e) {
                bad++;
                println("SKIP " + p[0] + ": " + e.getMessage());
            }
        }
        println("SYMBOLS applied=" + ok + " skipped=" + bad);
    }
}
