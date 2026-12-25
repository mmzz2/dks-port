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
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Locale;
import java.util.Map;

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

    static final class Missing extends IOException {
        Missing(String names) { super(names); }
    }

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

    static boolean ready(Context c) { return new File(folder(c), "DKS.EXE").exists(); }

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
        List<String> missing = new ArrayList<>();
        for (String f : FILES) if (!found.containsKey(f)) missing.add(f);
        if (missing.size() > 5) throw new Missing(String.join(", ", missing.subList(0, 3)) + " … (" + missing.size() + ")");
        if (!missing.isEmpty()) throw new Missing(String.join(", ", missing));
        copy(c, name -> r.openInputStream(found.get(name)));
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
