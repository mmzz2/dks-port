package dev.dksport.elcid;

import android.os.Process;

import org.libsdl.app.SDLActivity;

/** 게임 화면. 네이티브 코드(libmain.so)의 main을 부른다. */
public class GameActivity extends SDLActivity {
    @Override
    protected String[] getArguments() {
        return new String[] {
            "--data", GameData.folder(this).getPath(),
            "--save", GameData.saves(this).getPath(),
        };
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        if (isFinishing()) Process.killProcess(Process.myPid());  // 이 프로세스에는 게임만 있다
    }
}
