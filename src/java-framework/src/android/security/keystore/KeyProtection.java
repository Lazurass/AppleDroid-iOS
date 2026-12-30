// Started from tools/compat/genstubs.py: a property holder whose Builder keeps what it is given (the alias and purposes too).
package android.security.keystore;

@SuppressWarnings({"unchecked", "rawtypes", "deprecation"})
public final class KeyProtection implements java.security.KeyStore.ProtectionParameter {
    private final java.util.HashMap<String, Object> appleDroidProps = new java.util.HashMap<>();
    public java.lang.String[] getBlockModes() { return (java.lang.String[]) appleDroidProps.get("BlockModes"); }
    public long getBoundToSpecificSecureUserId() { return (appleDroidProps.get("BoundToSpecificSecureUserId") instanceof Long ? (Long) appleDroidProps.get("BoundToSpecificSecureUserId") : 0L); }
    public java.lang.String[] getDigests() { return (java.lang.String[]) appleDroidProps.get("Digests"); }
    public java.lang.String[] getEncryptionPaddings() { return (java.lang.String[]) appleDroidProps.get("EncryptionPaddings"); }
    public java.util.Date getKeyValidityForConsumptionEnd() { return (java.util.Date) appleDroidProps.get("KeyValidityForConsumptionEnd"); }
    public java.util.Date getKeyValidityForOriginationEnd() { return (java.util.Date) appleDroidProps.get("KeyValidityForOriginationEnd"); }
    public java.util.Date getKeyValidityStart() { return (java.util.Date) appleDroidProps.get("KeyValidityStart"); }
    public int getMaxUsageCount() { return (appleDroidProps.get("MaxUsageCount") instanceof Integer ? (Integer) appleDroidProps.get("MaxUsageCount") : 0); }
    public java.util.Set getMgf1Digests() { return (appleDroidProps.get("Mgf1Digests") != null ? (java.util.Set) appleDroidProps.get("Mgf1Digests") : new java.util.HashSet()); }
    public int getPurposes() { return (appleDroidProps.get("Purposes") instanceof Integer ? (Integer) appleDroidProps.get("Purposes") : 0); }
    public java.lang.String[] getSignaturePaddings() { return (java.lang.String[]) appleDroidProps.get("SignaturePaddings"); }
    public int getUserAuthenticationType() { return (appleDroidProps.get("UserAuthenticationType") instanceof Integer ? (Integer) appleDroidProps.get("UserAuthenticationType") : 0); }
    public int getUserAuthenticationValidityDurationSeconds() { return (appleDroidProps.get("UserAuthenticationValidityDurationSeconds") instanceof Integer ? (Integer) appleDroidProps.get("UserAuthenticationValidityDurationSeconds") : 0); }
    public boolean isCriticalToDeviceEncryption() { return (appleDroidProps.get("CriticalToDeviceEncryption") instanceof Boolean ? (Boolean) appleDroidProps.get("CriticalToDeviceEncryption") : false); }
    public boolean isDigestsSpecified() { return (appleDroidProps.get("DigestsSpecified") instanceof Boolean ? (Boolean) appleDroidProps.get("DigestsSpecified") : false); }
    public boolean isInvalidatedByBiometricEnrollment() { return (appleDroidProps.get("InvalidatedByBiometricEnrollment") instanceof Boolean ? (Boolean) appleDroidProps.get("InvalidatedByBiometricEnrollment") : false); }
    public boolean isMgf1DigestsSpecified() { return (appleDroidProps.get("Mgf1DigestsSpecified") instanceof Boolean ? (Boolean) appleDroidProps.get("Mgf1DigestsSpecified") : false); }
    public boolean isRandomizedEncryptionRequired() { return (appleDroidProps.get("RandomizedEncryptionRequired") instanceof Boolean ? (Boolean) appleDroidProps.get("RandomizedEncryptionRequired") : false); }
    public boolean isRollbackResistant() { return (appleDroidProps.get("RollbackResistant") instanceof Boolean ? (Boolean) appleDroidProps.get("RollbackResistant") : false); }
    public boolean isStrongBoxBacked() { return (appleDroidProps.get("StrongBoxBacked") instanceof Boolean ? (Boolean) appleDroidProps.get("StrongBoxBacked") : false); }
    public boolean isUnlockedDeviceRequired() { return (appleDroidProps.get("UnlockedDeviceRequired") instanceof Boolean ? (Boolean) appleDroidProps.get("UnlockedDeviceRequired") : false); }
    public boolean isUserAuthenticationRequired() { return (appleDroidProps.get("UserAuthenticationRequired") instanceof Boolean ? (Boolean) appleDroidProps.get("UserAuthenticationRequired") : false); }
    public boolean isUserAuthenticationValidWhileOnBody() { return (appleDroidProps.get("UserAuthenticationValidWhileOnBody") instanceof Boolean ? (Boolean) appleDroidProps.get("UserAuthenticationValidWhileOnBody") : false); }
    public boolean isUserConfirmationRequired() { return (appleDroidProps.get("UserConfirmationRequired") instanceof Boolean ? (Boolean) appleDroidProps.get("UserConfirmationRequired") : false); }
    public boolean isUserPresenceRequired() { return (appleDroidProps.get("UserPresenceRequired") instanceof Boolean ? (Boolean) appleDroidProps.get("UserPresenceRequired") : false); }
    protected KeyProtection() {}
    public static final class Builder {
        private final java.util.HashMap<String, Object> appleDroidProps = new java.util.HashMap<>();
        public Builder(int p0) { appleDroidProps.put("Purposes", p0); }
        public android.security.keystore.KeyProtection build() { android.security.keystore.KeyProtection x = new android.security.keystore.KeyProtection(); x.appleDroidProps.putAll(appleDroidProps); return x; }
        public android.security.keystore.KeyProtection.Builder setBlockModes(java.lang.String[] p0) { appleDroidProps.put("BlockModes", p0); return this; }
        public android.security.keystore.KeyProtection.Builder setBoundToSpecificSecureUserId(long p0) { appleDroidProps.put("BoundToSpecificSecureUserId", Long.valueOf(p0)); return this; }
        public android.security.keystore.KeyProtection.Builder setCriticalToDeviceEncryption(boolean p0) { appleDroidProps.put("CriticalToDeviceEncryption", Boolean.valueOf(p0)); return this; }
        public android.security.keystore.KeyProtection.Builder setDigests(java.lang.String[] p0) { appleDroidProps.put("Digests", p0); return this; }
        public android.security.keystore.KeyProtection.Builder setEncryptionPaddings(java.lang.String[] p0) { appleDroidProps.put("EncryptionPaddings", p0); return this; }
        public android.security.keystore.KeyProtection.Builder setInvalidatedByBiometricEnrollment(boolean p0) { appleDroidProps.put("InvalidatedByBiometricEnrollment", Boolean.valueOf(p0)); return this; }
        public android.security.keystore.KeyProtection.Builder setIsStrongBoxBacked(boolean p0) { appleDroidProps.put("IsStrongBoxBacked", Boolean.valueOf(p0)); return this; }
        public android.security.keystore.KeyProtection.Builder setKeyValidityEnd(java.util.Date p0) { appleDroidProps.put("KeyValidityEnd", p0); return this; }
        public android.security.keystore.KeyProtection.Builder setKeyValidityForConsumptionEnd(java.util.Date p0) { appleDroidProps.put("KeyValidityForConsumptionEnd", p0); return this; }
        public android.security.keystore.KeyProtection.Builder setKeyValidityForOriginationEnd(java.util.Date p0) { appleDroidProps.put("KeyValidityForOriginationEnd", p0); return this; }
        public android.security.keystore.KeyProtection.Builder setKeyValidityStart(java.util.Date p0) { appleDroidProps.put("KeyValidityStart", p0); return this; }
        public android.security.keystore.KeyProtection.Builder setMaxUsageCount(int p0) { appleDroidProps.put("MaxUsageCount", Integer.valueOf(p0)); return this; }
        public android.security.keystore.KeyProtection.Builder setMgf1Digests(java.lang.String[] p0) { appleDroidProps.put("Mgf1Digests", p0); return this; }
        public android.security.keystore.KeyProtection.Builder setRandomizedEncryptionRequired(boolean p0) { appleDroidProps.put("RandomizedEncryptionRequired", Boolean.valueOf(p0)); return this; }
        public android.security.keystore.KeyProtection.Builder setRollbackResistant(boolean p0) { appleDroidProps.put("RollbackResistant", Boolean.valueOf(p0)); return this; }
        public android.security.keystore.KeyProtection.Builder setSignaturePaddings(java.lang.String[] p0) { appleDroidProps.put("SignaturePaddings", p0); return this; }
        public android.security.keystore.KeyProtection.Builder setUnlockedDeviceRequired(boolean p0) { appleDroidProps.put("UnlockedDeviceRequired", Boolean.valueOf(p0)); return this; }
        public android.security.keystore.KeyProtection.Builder setUserAuthenticationParameters(int p0, int p1) { return this; }
        public android.security.keystore.KeyProtection.Builder setUserAuthenticationRequired(boolean p0) { appleDroidProps.put("UserAuthenticationRequired", Boolean.valueOf(p0)); return this; }
        public android.security.keystore.KeyProtection.Builder setUserAuthenticationValidWhileOnBody(boolean p0) { appleDroidProps.put("UserAuthenticationValidWhileOnBody", Boolean.valueOf(p0)); return this; }
        public android.security.keystore.KeyProtection.Builder setUserAuthenticationValidityDurationSeconds(int p0) { appleDroidProps.put("UserAuthenticationValidityDurationSeconds", Integer.valueOf(p0)); return this; }
        public android.security.keystore.KeyProtection.Builder setUserConfirmationRequired(boolean p0) { appleDroidProps.put("UserConfirmationRequired", Boolean.valueOf(p0)); return this; }
        public android.security.keystore.KeyProtection.Builder setUserPresenceRequired(boolean p0) { appleDroidProps.put("UserPresenceRequired", Boolean.valueOf(p0)); return this; }
        Builder() { this((int) 0); }
    }
}
