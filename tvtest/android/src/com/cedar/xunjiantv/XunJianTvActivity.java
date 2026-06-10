package com.cedar.xunjiantv;

import org.qtproject.qt.android.bindings.QtActivity;

public class XunJianTvActivity extends QtActivity {
    @Override
    public void onBackPressed() {
        // 不调用 super.onBackPressed()，防止 Android 直接 finish()
        // 让 Qt 的 Keys.onBackPressed 在 QML 中处理
    }
}
