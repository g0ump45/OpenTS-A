// SPDX-License-Identifier: GPL-3.0-or-later
#ifdef __ANDROID__
#include "android_relay_socket.h"
#include <jni.h>

namespace {
class JniCall {
public:
	explicit JniCall(JavaVM * vm) : Vm(vm)
	{
		if (Vm->GetEnv(reinterpret_cast<void **>(&Env), JNI_VERSION_1_6) != JNI_OK) {
			Attached = Vm->AttachCurrentThread(&Env, nullptr) == JNI_OK;
			if (!Attached) Env = nullptr;
		}
	}
	~JniCall()
	{
		if (Env && Env->ExceptionCheck()) Env->ExceptionClear();
		if (Attached) Vm->DetachCurrentThread();
	}
	JNIEnv * Env = nullptr;
private:
	JavaVM * Vm;
	bool Attached = false;
};

class AndroidRelay final : public RelayConnection {
public:
	AndroidRelay(JavaVM * vm, jobject client, jmethodID getSeat, jmethodID send, jmethodID receive, jmethodID close, jmethodID matchEvent)
		: Vm(vm), Client(client), GetSeat(getSeat), SendPacket(send), ReceivePacket(receive), Close(close), MatchEvent(matchEvent) {}

	~AndroidRelay() override
	{
		JniCall call(Vm);
		if (auto * env = call.Env) {
			env->CallVoidMethod(Client, Close);
			env->DeleteGlobalRef(Client);
		}
	}

	int Seat() const override
	{
		JniCall call(Vm);
		auto * env = call.Env;
		if (!env) return -2;
		int result = env->CallIntMethod(Client, GetSeat);
		return env->ExceptionCheck() ? -2 : result;
	}

	bool Connected() const override { return Seat() >= 0; }

	bool Match_Event(char const * type, char const * first, char const * second) override
	{
		JniCall call(Vm);
		auto * env = call.Env;
		if (!env || env->PushLocalFrame(4) != JNI_OK) return false;
		jstring event = env->NewStringUTF(type);
		jstring a = env->NewStringUTF(first);
		jstring b = env->NewStringUTF(second);
		bool const sent = !env->ExceptionCheck() && env->CallBooleanMethod(Client, MatchEvent, event, a, b);
		env->PopLocalFrame(nullptr);
		return sent && !env->ExceptionCheck();
	}

	bool Send(unsigned channel, unsigned seat, void const * data, int length) override
	{
		if (channel > 1 || seat > 7 || length <= 0 || length > 1400) return false;
		JniCall call(Vm);
		auto * env = call.Env;
		if (!env) return false;
		jbyteArray packet = env->NewByteArray(length + 2);
		if (!packet) return false;
		jbyte header[] = {jbyte(seat), jbyte(channel)};
		env->SetByteArrayRegion(packet, 0, 2, header);
		env->SetByteArrayRegion(packet, 2, length, static_cast<jbyte const *>(data));
		bool const ok = !env->ExceptionCheck() && env->CallBooleanMethod(Client, SendPacket, packet);
		env->DeleteLocalRef(packet);
		return ok && !env->ExceptionCheck();
	}

	TransferResult Receive(unsigned channel, void * data, int capacity, unsigned & seat) override
	{
		JniCall call(Vm);
		auto * env = call.Env;
		if (!env) return {SocketError::OTHER, 0};
		auto packet = static_cast<jbyteArray>(env->CallObjectMethod(Client, ReceivePacket, jint(channel)));
		if (env->ExceptionCheck()) return {SocketError::OTHER, 0};
		if (!packet) return {SocketError::WOULD_BLOCK, 0};
		int const length = env->GetArrayLength(packet);
		TransferResult result{SocketError::MESSAGE_SIZE, 0};
		if (length >= 3 && length <= capacity + 2 && length <= 1402) {
			jbyte header[2]{};
			env->GetByteArrayRegion(packet, 0, 2, header);
			if (header[0] >= 0 && header[0] < 8 && header[1] == int(channel)) {
				seat = header[0];
				env->GetByteArrayRegion(packet, 2, length - 2, static_cast<jbyte *>(data));
				result = {SocketError::NONE, length - 2};
			}
		}
		env->DeleteLocalRef(packet);
		return env->ExceptionCheck() ? TransferResult{SocketError::OTHER, 0} : result;
	}

private:
	JavaVM * Vm;
	jobject Client;
	jmethodID GetSeat, SendPacket, ReceivePacket, Close, MatchEvent;
};
}

std::shared_ptr<RelayConnection> Android_Create_Relay(JavaVM * vm, jobject activity,
	std::string const & origin, std::string const & room, std::string const & token,
	std::string const & joinKey, bool host)
{
	JniCall call(vm);
	auto * env = call.Env;
	if (!env || env->PushLocalFrame(8) != JNI_OK) return {};
	std::shared_ptr<RelayConnection> result;
	auto type = env->GetObjectClass(activity);
	auto method = env->GetMethodID(type, "openGameRelay",
		"(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Z)Lcom/opents/game/GameRelay;");
	if (method) {
		auto jOrigin = env->NewStringUTF(origin.c_str());
		auto jRoom = env->NewStringUTF(room.c_str());
		auto jToken = env->NewStringUTF(token.c_str());
		auto jJoin = env->NewStringUTF(joinKey.c_str());
		auto client = !env->ExceptionCheck()
			? env->CallObjectMethod(activity, method, jOrigin, jRoom, jToken, jJoin, jboolean(host)) : nullptr;
		if (client && !env->ExceptionCheck()) {
			auto clientType = env->GetObjectClass(client);
			auto seat = env->GetMethodID(clientType, "seat", "()I");
			auto send = env->GetMethodID(clientType, "send", "([B)Z");
			auto receive = env->GetMethodID(clientType, "receive", "(I)[B");
			auto close = env->GetMethodID(clientType, "close", "()V");
			auto matchEvent = env->GetMethodID(clientType, "matchEvent", "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)Z");
			if (seat && send && receive && close && matchEvent) {
				auto retained = env->NewGlobalRef(client);
				if (retained) result = std::make_shared<AndroidRelay>(vm, retained, seat, send, receive, close, matchEvent);
			}
		}
	}
	env->PopLocalFrame(nullptr);
	return result;
}
#endif
