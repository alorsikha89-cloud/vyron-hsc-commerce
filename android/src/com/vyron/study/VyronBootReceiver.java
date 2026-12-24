package com.vyron.study;

import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;

public class VyronBootReceiver extends BroadcastReceiver {
    @Override
    public void onReceive(Context context, Intent intent) {
        if (Intent.ACTION_BOOT_COMPLETED.equals(intent.getAction())) {
            SharedPreferences sp = context.getSharedPreferences(VyronAlarmReceiver.PREFS, Context.MODE_PRIVATE);
            if (sp.getBoolean("enabled", true)) {
                int hour = sp.getInt("hour", 7);
                int minute = sp.getInt("minute", 0);
                String label = sp.getString("label", "পড়াশোনার সময় (HSC Commerce)");
                VyronAlarmReceiver.scheduleAlarm(context, hour, minute, label, false);
            }
        }
    }
}
