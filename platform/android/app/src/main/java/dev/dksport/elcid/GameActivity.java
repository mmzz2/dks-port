package dev.dksport.elcid;

import android.app.AlertDialog;
import android.content.Intent;
import android.media.AudioManager;
import android.net.Uri;
import android.os.Bundle;
import android.os.Process;
import android.widget.Toast;

import org.libsdl.app.SDLActivity;

import java.io.IOException;

/** 게임 화면. 네이티브 코드(libmain.so)의 main을 부른다. */
public class GameActivity extends SDLActivity {
    private static final int MENU = 0x8000;  // 화면의 ≡ 단추
    private static final int EXPORT = 7001, IMPORT = 7002;

    private static native void nativeMute(boolean on);
    private static native void nativeRestart();

    private final AudioManager.OnAudioFocusChangeListener focus = change -> {
        if (mBrokenLibraries) return;
        if (change == AudioManager.AUDIOFOCUS_GAIN) nativeMute(false);
        else if (change != AudioManager.AUDIOFOCUS_LOSS_TRANSIENT_CAN_DUCK) nativeMute(true);
    };

    @Override
    protected String[] getArguments() {
        return new String[] {
            "--data", GameData.folder(this).getPath(),
            "--save", GameData.saves(this).getPath(),
        };
    }

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        setVolumeControlStream(AudioManager.STREAM_MUSIC);
    }

    /** 게임하는 동안만 소리를 차지한다. 통화처럼 다른 앱이 가져가면 돌려줄 때까지 조용히 한다. */
    @SuppressWarnings("deprecation")  // 새 방식은 안드로이드 8부터다
    @Override
    protected void onResume() {
        super.onResume();
        if (mBrokenLibraries) return;
        int got = audio().requestAudioFocus(focus, AudioManager.STREAM_MUSIC, AudioManager.AUDIOFOCUS_GAIN);
        nativeMute(got != AudioManager.AUDIOFOCUS_REQUEST_GRANTED);
    }

    @SuppressWarnings("deprecation")
    @Override
    protected void onPause() {
        audio().abandonAudioFocus(focus);
        super.onPause();
    }

    private AudioManager audio() { return (AudioManager) getSystemService(AUDIO_SERVICE); }

    @Override
    protected boolean onUnhandledMessage(int command, Object param) {
        if (command != MENU) return false;
        CharSequence[] items = {getString(R.string.menu_export), getString(R.string.menu_import), getString(R.string.menu_title), getString(R.string.menu_quit)};
        new AlertDialog.Builder(this)
            .setTitle(R.string.app_name)
            .setItems(items, (d, which) -> {
                if (which == 0) exportSave();
                else if (which == 1) confirm(R.string.import_confirm, () -> pick(new Intent(Intent.ACTION_OPEN_DOCUMENT), IMPORT));
                else if (which == 2) confirm(R.string.title_confirm, GameActivity::nativeRestart);
                else finish();
            })
            .setNegativeButton(R.string.menu_back, null)
            .show();
        return true;
    }

    private void confirm(int text, Runnable then) {
        new AlertDialog.Builder(this).setMessage(text)
            .setPositiveButton(android.R.string.ok, (d, w) -> then.run())
            .setNegativeButton(android.R.string.cancel, null).show();
    }

    private void exportSave() {
        if (!GameData.save(this).exists()) toast(getString(R.string.export_none));
        else pick(new Intent(Intent.ACTION_CREATE_DOCUMENT).putExtra(Intent.EXTRA_TITLE, GameData.SAVE), EXPORT);
    }

    private void pick(Intent intent, int request) {
        try {
            startActivityForResult(intent.addCategory(Intent.CATEGORY_OPENABLE).setType(request == EXPORT ? "application/octet-stream" : "*/*"), request);
        } catch (android.content.ActivityNotFoundException e) {
            toast(getString(R.string.no_picker));
        }
    }

    @Override
    protected void onActivityResult(int request, int result, Intent data) {
        super.onActivityResult(request, result, data);
        Uri uri = data == null ? null : data.getData();
        if ((request != EXPORT && request != IMPORT) || result != RESULT_OK || uri == null) return;
        try {
            if (request == EXPORT) GameData.exportSave(this, uri);
            else {
                GameData.importSave(this, uri);
                nativeRestart();
            }
            toast(getString(request == EXPORT ? R.string.export_done : R.string.import_done));
        } catch (GameData.NotSave e) {
            toast(getString(R.string.import_bad));
        } catch (IOException | RuntimeException e) {
            toast(getString(R.string.file_failed, e.getMessage()));
        }
    }

    private void toast(String text) { Toast.makeText(this, text, Toast.LENGTH_LONG).show(); }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        if (isFinishing()) Process.killProcess(Process.myPid());  // 이 프로세스에는 게임만 있다
    }
}
