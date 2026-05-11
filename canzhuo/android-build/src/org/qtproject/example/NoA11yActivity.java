package org.qtproject.example;

import org.qtproject.qt.android.bindings.QtActivity;
import android.os.Bundle;
import android.view.accessibility.AccessibilityEvent;
import android.view.View;

/**
 * 绕过 MIUI 无障碍服务导致的 Qt OpenGL 死锁问题。
 */
public class NoA11yActivity extends QtActivity {

    @Override
    public void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        // 窗口创建后立即阻止无障碍访问
        View rootView = getWindow().getDecorView().getRootView();
        if (rootView != null) {
            rootView.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO);
        }
    }

    @Override
    public boolean dispatchPopulateAccessibilityEvent(AccessibilityEvent event) {
        // 阻断所有无障碍事件，防止触发死锁保护器
        return false;
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) {
            View rootView = getWindow().getDecorView().getRootView();
            if (rootView != null) {
                rootView.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO);
            }
        }
    }
}
