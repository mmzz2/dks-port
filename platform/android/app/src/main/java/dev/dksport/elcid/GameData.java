package dev.dksport.elcid;

import android.content.ContentResolver;
import android.content.Context;
import android.database.Cursor;
import android.net.Uri;
import android.provider.DocumentsContract;
import android.provider.DocumentsContract.Document;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.io.RandomAccessFile;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.Collections;
import java.util.HashMap;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.zip.CRC32;
import java.util.zip.CheckedInputStream;
import java.util.zip.ZipEntry;
import java.util.zip.ZipException;
import java.util.zip.ZipFile;

/** 원본 게임 파일을 앱 안의 폴더에 준비한다. */
final class GameData {
    private static final String ASSETS = "elcid";
    /** 게임이 읽는 파일. 하나라도 없으면 받아들이지 않는다. */
    private static final String[] FILES = {
        "DKS.EXE", "BBM.0", "BBM.1", "BGTO.0", "DEMO.0", "DITO.0", "DITO.1", "DITO.2", "DLM.0", "LAN.0", "LBR", "LBR0", "LBR1", "LBR2",
        "LBR3", "LBR5", "LBR6", "LBR7", "LBR8", "LBR9", "MAT.0", "MFMK.0", "MOHO.0", "MOHO.1", "MOSTER.0", "MOSTER.1", "RPGTXT.0",
        "RPGTXT.0S", "RPGTXT.1", "RPGTXT.1S", "RPGTXT.2", "RPGTXT.2S", "RPGTXT.FNT", "SOUND.0", "SSF.0", "VOC.0",
    };
    private static final long MAX_SIZE = 16 << 20;  // 가장 큰 원본 파일보다 넉넉하게
    private static final long MAX_ZIP = 256 << 20;

    static final class Missing extends IOException {
        Missing(String names) { super(names); }
    }

    static final class NotZip extends IOException {}

    /** 이 이식판이 읽을 수 없는 판본의 DKS.EXE. */
    static final class WrongGame extends IOException {}

    static final class NotSave extends IOException {}

    static final String SAVE = "LBR3";
    /** 저장 다섯 칸의 묶음 수. main_sdl.cpp의 BANKS와 같다. */
    static final int BANKS = 4;
    /** 세이브 파일의 앞부분만 저장 다섯 칸이고, 뒤는 게임이 읽기만 하는 자료다. */
    private static final int SLOTS = 7510;

    private interface Source {
        InputStream open(String name) throws IOException;
    }

    static File folder(Context c) { return new File(c.getFilesDir(), "ELCID"); }

    static File saves(Context c) { return new File(c.getFilesDir(), "save"); }

    /** 그 묶음에 한 번이라도 저장하면 생긴다. bank는 0부터. */
    static File save(Context c, int bank) { return new File(saves(c), bank == 0 ? SAVE : SAVE + "-" + (bank + 1)); }

    /** 원본 게임에서도 그대로 쓸 수 있는 LBR3 파일로 내보낸다. */
    static void exportSave(Context c, int bank, Uri to) throws IOException {
        byte[] d;
        try (InputStream in = new FileInputStream(save(c, bank))) { d = read(in); }
        try (OutputStream out = c.getContentResolver().openOutputStream(to, "wt")) {
            if (out == null) throw new IOException(SAVE);
            out.write(d);
        }
    }

    /** 다른 LBR3의 저장 다섯 칸을 가져온다. 쓰던 것은 이름 끝에 .old를 붙여 남긴다. */
    static void importSave(Context c, int bank, Uri from) throws IOException {
        byte[] d, base;
        try (InputStream in = c.getContentResolver().openInputStream(from)) {
            if (in == null) throw new IOException(SAVE);
            d = read(in);
        }
        try (InputStream in = new FileInputStream(new File(folder(c), SAVE))) { base = read(in); }
        if (d.length != base.length) throw new NotSave();
        for (int i = SLOTS; i < d.length; i++) if (d[i] != base[i]) throw new NotSave();  // 뒷부분은 어느 LBR3나 같다
        File to = save(c, bank), tmp = new File(saves(c), SAVE + ".tmp");
        if (!saves(c).isDirectory() && !saves(c).mkdirs()) throw new IOException(saves(c).getPath());
        try (FileOutputStream out = new FileOutputStream(tmp)) { out.write(d); }
        if (to.exists() && !to.renameTo(new File(saves(c), to.getName() + ".old"))) throw new IOException(to.getPath());
        if (!tmp.renameTo(to)) throw new IOException(to.getPath());
    }

    private static byte[] read(InputStream in) throws IOException {
        ByteArrayOutputStream out = new ByteArrayOutputStream();
        byte[] buf = new byte[1 << 13];
        for (int n; (n = in.read(buf)) > 0; ) {
            if (out.size() + n > MAX_SIZE) throw new NotSave();
            out.write(buf, 0, n);
        }
        return out.toByteArray();
    }

    /** 못 쓰는 DKS.EXE가 들어 있으면 준비되지 않은 것으로 보아 다시 고르게 한다. */
    static boolean ready(Context c) { return supported(new File(folder(c), "DKS.EXE")); }

    /** dos.cpp의 loadGame과 같은 검사: EXE 형식, 크기, 데이터 세그먼트(39B2)의 0x292에 있는 파일 이름. */
    private static boolean supported(File exe) {
        try (RandomAccessFile f = new RandomAccessFile(exe, "r")) {
            if (f.length() < 0x4400 + 249830 || f.readUnsignedByte() != 'M' || f.readUnsignedByte() != 'Z') return false;
            f.seek(8);
            int head = (f.readUnsignedByte() | f.readUnsignedByte() << 8) * 16;
            byte[] name = new byte[6];
            f.seek(head + 0x39B2 * 16 + 0x292);
            f.readFully(name);
            return new String(name, StandardCharsets.ISO_8859_1).equals("ssf.0\0");
        } catch (IOException e) {
            return false;
        }
    }

    static boolean bundled(Context c) {
        try {
            String[] names = c.getAssets().list(ASSETS);
            return names != null && names.length > 0;
        } catch (IOException e) {
            return false;
        }
    }

    static void copyBundled(Context c) throws IOException {
        copy(c, name -> c.getAssets().open(ASSETS + "/" + name));
    }

    /** 사용자가 고른 폴더. 파일 이름의 대소문자는 가리지 않는다. */
    static void copyTree(Context c, Uri tree) throws IOException {
        ContentResolver r = c.getContentResolver();
        Uri children = DocumentsContract.buildChildDocumentsUriUsingTree(tree, DocumentsContract.getTreeDocumentId(tree));
        Map<String, Uri> found = new HashMap<>();
        try (Cursor q = r.query(children, new String[] {Document.COLUMN_DOCUMENT_ID, Document.COLUMN_DISPLAY_NAME}, null, null, null)) {
            while (q != null && q.moveToNext())
                found.put(q.getString(1).toUpperCase(Locale.ROOT), DocumentsContract.buildDocumentUriUsingTree(tree, q.getString(0)));
        }
        check(found);
        copy(c, name -> r.openInputStream(found.get(name)));
    }

    /** 사용자가 고른 zip. 게임이 안쪽 폴더에 들어 있어도 된다. */
    static void copyZip(Context c, Uri from) throws IOException {
        File tmp = new File(c.getCacheDir(), "pick.zip");
        try {
            try (InputStream in = c.getContentResolver().openInputStream(from); FileOutputStream out = new FileOutputStream(tmp)) {
                if (in == null) throw new IOException(from.toString());
                byte[] buf = new byte[1 << 16];
                long total = 0;
                for (int n; (n = in.read(buf)) > 0; ) {
                    if ((total += n) > MAX_ZIP) throw new NotZip();
                    out.write(buf, 0, n);
                }
            }
            // 한글 폴더 이름은 CP949일 때가 많다. 이름을 UTF-8로 읽으면 열지 못하므로 어떤 바이트든 받는 것으로 읽는다
            try (ZipFile zip = new ZipFile(tmp, StandardCharsets.ISO_8859_1)) {
                Map<String, Map<String, ZipEntry>> folders = new HashMap<>();
                for (ZipEntry e : Collections.list(zip.entries())) {
                    String path = e.getName().replace('\\', '/').toUpperCase(Locale.ROOT);
                    int cut = path.lastIndexOf('/') + 1;
                    folders.computeIfAbsent(path.substring(0, cut), k -> new HashMap<>()).put(path.substring(cut), e);
                }
                Map<String, ZipEntry> best = new HashMap<>();
                for (Map<String, ZipEntry> f : folders.values()) if (missing(f).size() < missing(best).size()) best = f;
                check(best);
                Map<String, ZipEntry> found = best;
                copy(c, name -> checked(zip, found.get(name)));
            } catch (ZipException e) {
                throw new NotZip();
            }
        } finally {
            tmp.delete();
        }
    }

    /** ZipFile은 내용이 깨져도 모르고 넘어가므로 끝까지 읽었을 때 CRC를 맞춰 본다. */
    private static InputStream checked(ZipFile zip, ZipEntry e) throws IOException {
        return new CheckedInputStream(zip.getInputStream(e), new CRC32()) {
            @Override
            public int read(byte[] b, int off, int len) throws IOException {
                int n = super.read(b, off, len);
                if (n < 0 && getChecksum().getValue() != e.getCrc()) throw new ZipException(e.getName());
                return n;
            }
        };
    }

    private static List<String> missing(Map<String, ?> found) {
        List<String> names = new ArrayList<>();
        for (String f : FILES) if (!found.containsKey(f)) names.add(f);
        return names;
    }

    private static void check(Map<String, ?> found) throws Missing {
        List<String> names = missing(found);
        if (names.size() > 5) throw new Missing(String.join(", ", names.subList(0, 3)) + " … (" + names.size() + ")");
        if (!names.isEmpty()) throw new Missing(String.join(", ", names));
    }

    /** 임시 폴더에 다 복사한 뒤 이름을 바꿔, 도중에 끊겨도 반쪽짜리가 남지 않게 한다. */
    private static void copy(Context c, Source from) throws IOException {
        File to = folder(c), tmp = new File(c.getFilesDir(), "ELCID.tmp");
        clear(tmp);
        if (!tmp.mkdirs()) throw new IOException(tmp.getPath());
        byte[] buf = new byte[1 << 16];
        for (String name : FILES) {
            try (InputStream in = from.open(name); FileOutputStream out = new FileOutputStream(new File(tmp, name))) {
                if (in == null) throw new IOException(name);
                long total = 0;
                for (int n; (n = in.read(buf)) > 0; ) {
                    if ((total += n) > MAX_SIZE) throw new IOException(name);
                    out.write(buf, 0, n);
                }
            }
            if (name.equals("DKS.EXE") && !supported(new File(tmp, name))) {
                clear(tmp);
                throw new WrongGame();
            }
        }
        clear(to);
        if (!tmp.renameTo(to)) throw new IOException(to.getPath());
    }

    private static void clear(File dir) {
        File[] files = dir.listFiles();
        if (files != null) for (File f : files) f.delete();
        dir.delete();
    }

    private GameData() {}
}
