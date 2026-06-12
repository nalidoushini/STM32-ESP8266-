<template>
  <view class="dark-page">
    <!-- 顶部标题 -->
    <view class="dark-header">
      <text class="dark-title">烟雾报警器</text>
    </view>

    <!-- 数据仪表盘 -->
    <view class="dashboard-box">
      <view class="data-item">
        <image class="data-ico" src="../../static/temp.png"></image>
        <text class="data-desc">温度</text>
        <text class="data-num">{{ temp }}<span class="data-unit">℃</span></text>
      </view>
      <view class="data-item">
        <image class="data-ico" src="../../static/humi.png"></image>
        <text class="data-desc">湿度</text>
        <text class="data-num">{{ humi }}<span class="data-unit">%</span></text>
      </view>
      <view class="data-item">
        <image class="data-ico" src="../../static/smog.png"></image>
        <text class="data-desc">烟雾</text>
        <text class="data-num">{{ smog }}</text>
      </view>
    </view>

    <!-- 设备控制区 -->
    <view class="ctrl-box">
      <view class="ctrl-title">设备控制</view>
      <view class="ctrl-row">
        <view class="ctrl-item">
          <image class="ctrl-ico" src="../../static/fan.png"></image>
          <text class="ctrl-name">风扇</text>
          <switch :checked="fan" @change="onFanSwitch" color="#00e5ff" />
        </view>
        <!-- 蜂鸣器卡片：底色由烟雾阈值判断，文字由云端beep控制 -->
        <view class="alert-box" :class="beepStatus() ? 'ok' : 'warn'">
          <image class="ctrl-ico" src="../../static/beep.png"></image>
          <text class="ctrl-name">蜂鸣器</text>
          <view class="status-dot"></view>
          <text class="status-txt">{{ beep ? '告警中' : '正常' }}</text>
        </view>
      </view>
    </view>

    <!-- 参数调节区 -->
    <view class="slider-wrap">
      <view class="ctrl-title">参数阈值调节</view>
      <view class="slider-item">
        <view class="slider-label">烟雾阈值</view>
        <slider
          :value="smog_th"
          @change="sliderChangeSmogTh($event, 'slider1')"
          min="0"
          max="5"
          step="0.1"
          block-size="22"
          show-value
        />
      </view>
      <view class="slider-item">
        <view class="slider-label">风扇档位</view>
        <slider
          :value="fan_adj"
          @change="sliderChangeFan($event, 'slider2')"
          min="0"
          max="100"
          step="25"
          block-size="22"
          show-value
        />
      </view>
    </view>
  </view>
</template>

<script>
import {
  stringify
} from 'querystring';
const {
  createCommonToken
} = require('@/key.js')

const product_id = '1bE5Q7L6yq';
const device_name = 'd1';

export default {
  data() {
    return {
      temp: '',
      humi: '',
      smog: '',
      fan: false,
      fan_adj: '',
      beep: false,
      token: '',
      smog_th: 0.3,
      switch_flag: 0,
    }
  },
  onLoad() {
    const params = {
      author_key: 'cf3b969734bd4759b2e0d8117066f886',
      version: '2022-05-01',
      user_id: '512684',
    }
    this.token = createCommonToken(params);
  },
  onShow() {
    this.fetchDevData();
    setInterval(() => {
      this.fetchDevData();
    }, 3000)
  },
  methods: {
    fetchDevData() {
      uni.request({
        url: 'https://iot-api.heclouds.com/thingmodel/query-device-property',
        method: 'GET',
        data: {
          product_id: product_id,
          device_name: device_name
        },
        header: {
          'authorization': this.token
        },
        success: (res) => {
          console.log(res.data);
          console.log('----->' + res.data.data[0].time);

          // 解析蜂鸣器 beep（接口第0项，字符串转布尔）
          this.beep = res.data.data[0].value === 'true';
          // 解析其余传感器与设备状态
          this.temp = res.data.data[6].value;
          this.humi = res.data.data[3].value;
          this.smog = res.data.data[4].value;

          if (this.switch_flag == 1) this.switch_flag = 0;
          else this.fan = res.data.data[1].value === 'true';
        }
      });
    },
    onFanSwitch(event) {
      console.log(event.detail.value);
      this.switch_flag = 1;
      let value = event.detail.value;
      value ? this.fan_adj = 100 : this.fan_adj = 0;
      uni.request({
        url: 'https://iot-api.heclouds.com/thingmodel/set-device-property',
        method: 'POST',
        data: {
          product_id: product_id,
          device_name: device_name,
          params: {
            "fan": value
          }
        },
        header: {
          'authorization': this.token
        },
        success: () => {
          console.log('FAN ' + (value ? 'ON' : 'OFF') + ' !');
        }
      });
    },
    sliderChangeSmogTh(e, id) {
      console.log('value 发生变化：' + e.detail.value)
      this.smog_th = e.detail.value
      let key_th = {
        smog_th: this.smog_th,
      }
      uni.request({
        url: 'https://iot-api.heclouds.com/thingmodel/set-device-property',
        method: 'POST',
        data: {
          product_id: product_id,
          device_name: device_name,
          params: key_th
        },
        header: {
          'authorization': this.token
        },
        success: () => {
          console.log(key_th);
        }
      });
    },
    sliderChangeFan(e, id) {
      console.log('value 发生变化：' + e.detail.value)
      this.fan_adj = e.detail.value
      let key_th = {
        fan_adj: this.fan_adj,
      }
      uni.request({
        url: 'https://iot-api.heclouds.com/thingmodel/set-device-property',
        method: 'POST',
        data: {
          product_id: product_id,
          device_name: device_name,
          params: key_th
        },
        header: {
          'authorization': this.token
        },
        success: () => {
          console.log(key_th);
        }
      });
    },
    // 烟雾浓度对比阈值，控制卡片红绿底色
    beepStatus() {
      return parseFloat(this.smog) <= parseFloat(this.smog_th);
    }
  }
}
</script>

<style scoped>
/* 彻底禁止页面上下滚动 */
page {
  background: #0d1117;
  height: 100vh;
  overflow: hidden;
  position: fixed;
  width: 100%;
}
.dark-page {
  padding: 30rpx;
  height: 100vh;
  box-sizing: border-box;
  overflow: hidden;
}

/* 顶部标题 */
.dark-header {
  text-align: center;
  margin-bottom: 40rpx;
}
.dark-title {
  font-size: 46rpx;
  color: #00e5ff;
  font-weight: bold;
  letter-spacing: 4rpx;
}

/* 数据仪表盘 */
.dashboard-box {
  display: flex;
  justify-content: space-between;
  gap: 15rpx;
  margin-bottom: 35rpx;
}
.data-item {
  flex: 1;
  background: #1a202c;
  border-radius: 16rpx;
  padding: 30rpx 10rpx;
  text-align: center;
  border: 1rpx solid #2d3748;
}
.data-ico {
  width: 65rpx;
  height: 65rpx;
  margin-bottom: 12rpx;
}
.data-desc {
  font-size: 26rpx;
  color: #a0aec0;
  display: block;
  margin-bottom: 10rpx;
}
.data-num {
  font-size: 46rpx;
  font-weight: bold;
  color: #ffffff;
}
.data-unit {
  font-size: 26rpx;
  color: #718096;
}

/* 设备控制区 */
.ctrl-box {
  background: #1a202c;
  border-radius: 16rpx;
  padding: 25rpx;
  margin-bottom: 30rpx;
  border: 1rpx solid #2d3748;
}
.ctrl-title {
  font-size: 30rpx;
  color: #00e5ff;
  margin-bottom: 20rpx;
  border-bottom: 1rpx solid #2d3748;
  padding-bottom: 10rpx;
}
.ctrl-row {
  display: flex;
  gap: 20rpx;
}
.ctrl-item, .alert-box {
  flex: 1;
  height: 110rpx;
  border-radius: 12rpx;
  display: flex;
  align-items: center;
  padding: 0 20rpx;
  justify-content: space-between;
}
/* 风扇卡片底色 */
.ctrl-item {
  background: #2d3748;
}
.ctrl-ico {
  width: 55rpx;
  height: 55rpx;
}
.ctrl-name {
  font-size: 28rpx;
}

/* 蜂鸣器卡片整体变色 */
.alert-box.ok {
  background: #27ae60;
}
.alert-box.warn {
  background: #e74c3c;
}
.alert-box .ctrl-name,
.alert-box .status-txt {
  color: #ffffff;
}
.alert-box .ctrl-ico {
  filter: brightness(2);
}

/* 状态小圆点 */
.status-dot {
  width: 18rpx;
  height: 18rpx;
  border-radius: 50%;
  background: #fff;
  box-shadow: 0 0 6rpx #fff;
}

/* 滑块区域 */
.slider-wrap {
  background: #1a202c;
  border-radius: 16rpx;
  padding: 25rpx;
  border: 1rpx solid #2d3748;
}
.slider-item {
  margin-bottom: 25rpx;
}
.slider-label {
  font-size: 28rpx;
  color: #e2e8f0;
  margin-bottom: 12rpx;
}

/* 滑块样式 */
/deep/ uni-slider .slider-track {
  background: #2d3748 !important;
}
/deep/ uni-slider .slider-track-active {
  background: #00e5ff !important;
}
/deep/ uni-slider .slider-thumb {
  background: #00e5ff !important;
}
</style>