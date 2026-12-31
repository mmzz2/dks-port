package dev.dksport.elcid;

import android.app.Activity;
import android.content.ActivityNotFoundException;
import android.content.Intent;
import android.net.Uri;
import android.os.Bundle;
import android.view.Gravity;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.TextView;

import java.io.IOException;

/** 처음 뜨는 화면. 데이터가 준비돼 있으면 바로 게임으로 넘어간다. */
public class SetupActivity extends Activity {
    private static final int PICK = 1, PICK_ZIP = 2;
    private TextView text;
    private LinearLayout buttons;

    private interface Job {
        void run() throws IOException;
    }

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        if (GameData.ready(this)) {
            play();
            return;
        }
        int pad = (int) (24 * getResources().getDisplayMetrics().density);
        text = new TextView(this);
        text.setTextSize(18);
        text.setGravity(Gravity.CENTER);
        text.setPadding(0, 0, 0, pad);
        buttons = new LinearLayout(this);
        // 받은 곳에 따라 zip의 종류가 제각각으로 적혀 있어 종류로 거르지 않는다
        addButton(R.string.setup_pick_zip, new Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("*/*"), PICK_ZIP);
        addButton(R.string.setup_pick, new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE), PICK);
        LinearLayout box = new LinearLayout(this);
        box.setOrientation(LinearLayout.VERTICAL);
        box.setGravity(Gravity.CENTER);
        box.setPadding(pad, pad, pad, pad);
        box.addView(text);
        box.addView(buttons, new LinearLayout.LayoutParams(LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.WRAP_CONTENT));
        setContentView(box);
        if (GameData.bundled(this)) prepare(() -> GameData.copyBundled(this));
        else ask(getString(R.string.setup_text));
    }

    private void addButton(int label, Intent intent, int request) {
        Button b = new Button(this);
        b.setText(label);
        b.setOnClickListener(v -> {
            try {
                startActivityForResult(intent, request);
            } catch (ActivityNotFoundException e) {
                ask(getString(R.string.no_picker));
            }
        });
        buttons.addView(b);
    }

    @Override
    protected void onActivityResult(int request, int result, Intent data) {
        super.onActivityResult(request, result, data);
        Uri from = data == null ? null : data.getData();
        if (result != RESULT_OK || from == null) return;
        if (request == PICK) prepare(() -> GameData.copyTree(this, from));
        else if (request == PICK_ZIP) prepare(() -> GameData.copyZip(this, from));
    }

    private void prepare(Job job) {
        text.setText(R.string.setup_copying);
        buttons.setVisibility(LinearLayout.GONE);
        new Thread(() -> {
            String error = null;
            try {
                job.run();
            } catch (GameData.Missing e) {
                error = getString(R.string.setup_missing, e.getMessage());
            } catch (GameData.WrongGame e) {
                error = getString(R.string.setup_wrong);
            } catch (GameData.NotZip e) {
                error = getString(R.string.setup_not_zip);
            } catch (IOException | RuntimeException e) {
                error = getString(R.string.setup_failed, e.getMessage());
            }
            String message = error;
            runOnUiThread(() -> {
                if (isDestroyed()) return;
                if (message == null) play();
                else ask(message);
            });
        }).start();
    }

    private void ask(String message) {
        text.setText(message);
        buttons.setVisibility(LinearLayout.VISIBLE);
    }

    private void play() {
        startActivity(new Intent(this, GameActivity.class));
        finish();
    }
}
