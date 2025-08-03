package com.example.hethong_lora_modbus;

import android.os.Bundle;
import android.text.TextUtils;
import android.view.View;
import android.widget.EditText;
import android.widget.Switch;
import android.widget.TextView;
import android.widget.Toast;

import androidx.appcompat.app.AppCompatActivity;

import com.google.firebase.database.DataSnapshot;
import com.google.firebase.database.DatabaseError;
import com.google.firebase.database.DatabaseReference;
import com.google.firebase.database.FirebaseDatabase;
import com.google.firebase.database.ValueEventListener;

public class MainActivity extends AppCompatActivity {

    private EditText temp_limit, humidity_limit;
    private TextView temperature, humidity;
    private Switch relay1Switch, relay2Switch, relay3Switch, relay4Switch;

    private DatabaseReference databaseReference;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_main);

        // Định nghĩa các thành phần UI
        temperature=findViewById(R.id.temperature);
        humidity=findViewById(R.id.humidity);
        temp_limit = findViewById(R.id.temp_limit);
        humidity_limit = findViewById(R.id.humidity_limit);
        relay1Switch = findViewById(R.id.relay1);
        relay2Switch = findViewById(R.id.relay2);
        relay3Switch = findViewById(R.id.relay3);
        relay4Switch = findViewById(R.id.relay4);

        // Khởi tạo cơ sở dữ liệu Firebase
        databaseReference = FirebaseDatabase.getInstance().getReference();

        // Lắng nghe sự thay đổi trong các EditText và Switch để cập nhật dữ liệu Firebase
        temp_limit.setOnFocusChangeListener((v, hasFocus) -> {
            if (!hasFocus) {
                saveDataToFirebase();
            }
        });

        humidity_limit.setOnFocusChangeListener((v, hasFocus) -> {
            if (!hasFocus) {
                saveDataToFirebase();
            }
        });

        relay1Switch.setOnCheckedChangeListener((buttonView, isChecked) -> saveDataToFirebase());
        relay2Switch.setOnCheckedChangeListener((buttonView, isChecked) -> saveDataToFirebase());
        relay3Switch.setOnCheckedChangeListener((buttonView, isChecked) -> saveDataToFirebase());
        relay4Switch.setOnCheckedChangeListener((buttonView, isChecked) -> saveDataToFirebase());

        // Đọc dữ liệu từ Firebase và cập nhật UI
        readDataFromFirebase();

        // Lấy trạng thái của các switch
        boolean relay1Status = relay1Switch.isChecked();
        boolean relay2Status = relay2Switch.isChecked();
        boolean relay3Status = relay3Switch.isChecked();
        boolean relay4Status = relay4Switch.isChecked();

        // Cập nhật vào Firebase
        databaseReference.child("App/Thietbi_0").setValue(relay1Status ? "1" : "0");
        databaseReference.child("App/Thietbi_1").setValue(relay2Status ? "1" : "0");
        databaseReference.child("App/Thietbi_2").setValue(relay3Status ? "1" : "0");
        databaseReference.child("App/Thietbi_3").setValue(relay4Status ? "1" : "0");

        Toast.makeText(this, "Dữ liệu đã được lưu", Toast.LENGTH_SHORT).show();
    }

    private void readDataFromFirebase() {
        databaseReference.addValueEventListener(new ValueEventListener() {
            @Override
            public void onDataChange(DataSnapshot dataSnapshot) {
                // Lấy giá trị từ Firebase
                String humidity_chain = dataSnapshot.child("NodeData/do_am").getValue(String.class);
                String temp_chain = dataSnapshot.child("NodeData/nhiet_do").getValue(String.class);

                // Kiểm tra và thêm ký hiệu đơn vị đo nếu dữ liệu không null
                if (humidity_chain != null) {
                    humidity.setText(humidity_chain + "%");
                } else {
                    humidity.setText("N/A"); // Hiển thị N/A nếu không có giá trị
                }

                if (temp_chain != null) {
                    temperature.setText(temp_chain + "°C");
                } else {
                    temperature.setText("N/A"); // Hiển thị N/A nếu không có giá trị
                }
            }

            @Override
            public void onCancelled(DatabaseError databaseError) {
                Toast.makeText(MainActivity.this, "Đọc dữ liệu từ Firebase thất bại.", Toast.LENGTH_SHORT).show();
            }
        });
    }



    private void saveDataToFirebase() {
        String tempLimit = temp_limit.getText().toString().trim();
        String humidityLimit = humidity_limit.getText().toString().trim();

    //    temp_limit.setText(tempLimit + "°C");
    //    humidity_limit.setText(humidityLimit + "%");

        if (TextUtils.isEmpty(tempLimit) || TextUtils.isEmpty(humidityLimit)) {
            Toast.makeText(this, "Vui lòng nhập giá trị giới hạn", Toast.LENGTH_SHORT).show();
            return;
        }

        databaseReference.child("App/gioihan_doam").setValue(humidityLimit);
        databaseReference.child("App/gioihan_nhietdo").setValue(tempLimit);
    }
}
