// 게임 세그먼트의 함수를 하나씩 .c로 저장한다. 인자: <출력 폴더>
//@category DKS
import ghidra.app.decompiler.*;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.Function;
import java.io.File;
import java.nio.file.Files;

public class DecompileGame extends GhidraScript {
    static final long FIRST = 0x15a90, END = 0x40ea0; // 적재 세그먼트 0x1000 포함

    @Override
    public void run() throws Exception {
        DecompInterface d = new DecompInterface();
        d.openProgram(currentProgram);
        int ok = 0, bad = 0;
        for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
            long lin = f.getEntryPoint().getOffset();
            if (lin < FIRST || lin >= END || !f.getName().startsWith("_")) continue;
            DecompileResults r = d.decompileFunction(f, 60, monitor);
            if (r.decompileCompleted()) {
                Files.writeString(new File(getScriptArgs()[0], f.getName().substring(1) + ".c").toPath(),
                    "// " + f.getEntryPoint() + "\n" + r.getDecompiledFunction().getC());
                ok++;
            } else {
                bad++;
                println("FAIL " + f.getName() + ": " + r.getErrorMessage());
            }
        }
        println("DECOMPILE ok=" + ok + " failed=" + bad);
    }
}
