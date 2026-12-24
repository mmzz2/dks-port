package dev.dksport.elcid;

import android.app.Activity;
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
    private static final int PICK = 1;
    private TextView text;
    private Button button;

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
        button = new Button(this);
        button.setText(R.string.setup_pick);
        button.setOnClickListener(v -> startActivityForResult(new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE), PICK));
        LinearLayout box = new LinearLayout(this);
        box.setOrientation(LinearLayout.VERTICAL);
        box.setGravity(Gravity.CENTER);
        box.setPadding(pad, pad, pad, pad);
        box.addView(text);
        box.addView(button, new LinearLayout.LayoutParams(LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.WRAP_CONTENT));
        setContentView(box);
        if (GameData.bundled(this)) prepare(() -> GameData.copyBundled(this));
        else ask(getString(R.string.setup_text));
    }

    @Override
    protected void onActivityResult(int request, int result, Intent data) {
        super.onActivityResult(request, result, data);
        Uri tree = data == null ? null : data.getData();
        if (request == PICK && result == RESULT_OK && tree != null) prepare(() -> GameData.copyTree(this, tree));
    }

    private void prepare(Job job) {
        text.setText(R.string.setup_copying);
        button.setVisibility(Button.GONE);
        new Thread(() -> {
            String error = null;
            try {
                job.run();
            } catch (GameData.Missing e) {
                error = getString(R.string.setup_missing, e.getMessage());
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
        button.setVisibility(Button.VISIBLE);
    }

    private void play() {
        startActivity(new Intent(this, GameActivity.class));
        finish();
    }
}
