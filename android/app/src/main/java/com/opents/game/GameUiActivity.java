package com.opents.game;

import android.app.Activity;
import android.content.Context;
import android.content.res.Configuration;
import java.util.Locale;

abstract class GameUiActivity extends Activity {
    protected String uiGameLanguage(Context context) {
        return GameLanguage.readInstalled(context.getExternalFilesDir(null));
    }

    @Override protected void attachBaseContext(Context base) {
        if (GameLanguage.RUSSIAN.equals(uiGameLanguage(base))) {
            Configuration localized = new Configuration(base.getResources().getConfiguration());
            localized.setLocale(Locale.forLanguageTag(GameLanguage.RUSSIAN));
            base = base.createConfigurationContext(localized);
        }
        super.attachBaseContext(base);
    }
}
