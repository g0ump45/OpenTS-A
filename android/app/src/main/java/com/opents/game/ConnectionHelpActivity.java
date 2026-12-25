package com.opents.game;

import android.os.Bundle;
import android.widget.*;

public class ConnectionHelpActivity extends GameUiActivity {
    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        LinearLayout layout = new LinearLayout(this);
        layout.setOrientation(LinearLayout.VERTICAL);
        layout.setPadding(24, 16, 24, 16);
        layout.setBackgroundColor(0xff101a12);
        ScrollView scroll = new ScrollView(this);
        TextView instructions = new TextView(this);
        instructions.setTextColor(0xffa8e89a);
        instructions.setTextSize(18);
        instructions.setTextIsSelectable(true);
        instructions.setText(R.string.connection_instructions);
        scroll.addView(instructions);
        layout.addView(scroll, new LinearLayout.LayoutParams(-1, 0, 1));
        Button back = new Button(this);
        back.setText(R.string.action_back_to_game); back.setOnClickListener(v -> finish());
        layout.addView(back);
        setContentView(layout);
    }
}
